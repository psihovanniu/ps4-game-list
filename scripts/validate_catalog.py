import os
import json
import time
import hashlib
import math
import requests

from datetime import date
from pathlib import Path
from PIL import Image
from concurrent.futures import ThreadPoolExecutor

from fetch_games import GENRES, api_get

PLATFORM_ID = 18
WORKERS = 4

CATALOG = Path("games.json")
COVERS = Path("covers_v1")
REPORT = Path("catalog_validation.json")
OUTPUT = Path("games_verified.json")

HORROR_TAGS = {
    "horror",
    "survival-horror",
    "psychological-horror"
}


def save_json(path, data):
    temp = path.with_suffix(".tmp")

    temp.write_text(
        json.dumps(
            data,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    temp.replace(path)


def verify_game(game):

    game_id = int(game["id"])

    result = {
        "id": game_id,
        "name": game.get("name", ""),
        "errors": [],
        "changes": []
    }

    try:
        details = api_get(
            f"games/{game_id}"
        )

        if not details:
            result["errors"].append(
                "RAWG record not found"
            )
            return result, None

        if details.get("id") != game_id:
            result["errors"].append(
                "RAWG ID mismatch"
            )
            return result, None

        platform = next(
            (
                p for p in
                details.get("platforms", [])
                if p.get("platform", {}).get("id")
                == PLATFORM_ID
            ),
            None
        )

        if platform is None:
            result["errors"].append(
                "Not released for PS4"
            )
            return result, None

        released = platform.get(
            "released_at"
        )

        if not released:
            result["errors"].append(
                "PS4 release date unconfirmed"
            )
            return result, None

        try:
            release_date = date.fromisoformat(
                released
            )
        except ValueError:
            result["errors"].append(
                "Invalid PS4 release date"
            )
            return result, None

        if release_date > date.today():
            result["errors"].append(
                "PS4 release is in the future"
            )
            return result, None

        if release_date.year < 2013:
            result["errors"].append(
                "PS4 release date before 2013"
            )
            return result, None

        if details.get("tba"):
            result["errors"].append(
                "Release not confirmed"
            )
            return result, None

        verified = dict(game)

        name = details.get("name", "").strip()

        if not name:
            result["errors"].append(
                "Missing official name"
            )
            return result, None

        genres = [
            GENRES.get(g["name"], g["name"])
            for g in details.get("genres", [])
            if g.get("name")
        ]

        tags = sorted({
            t["slug"].lower()
            for t in details.get("tags", [])
            if t.get("slug")
        })

        horror = (
            "Хорроры" in genres
            or bool(
                HORROR_TAGS.intersection(tags)
            )
        )

        if horror and "Хорроры" not in genres:
            genres.append("Хорроры")

        rating = float(
            details.get("rating") or 0
        )

        if (
            not math.isfinite(rating)
            or not 0 <= rating <= 5
        ):
            result["errors"].append(
                "Invalid RAWG rating"
            )
            return result, None

        fields = {
            "name": name,
            "year": str(release_date.year),
            "rating": rating,
            "genres": list(dict.fromkeys(genres)),
            "tags": tags,
            "is_horror": horror,
            "ps4_verified": True,
            "ps4_release_date": released
        }

        for key, value in fields.items():

            if verified.get(key) != value:
                result["changes"].append(key)

            verified[key] = value

        return result, verified

    except Exception as error:

        result["errors"].append(
            type(error).__name__
        )

        return result, None


def verify_cover(game, hashes):

    game_id = int(game["id"])

    path = COVERS / f"{game_id}.jpg"

    if not path.is_file():
        return "Missing cover"

    try:
        with Image.open(path) as image:

            if image.size != (300, 450):
                return "Invalid cover size"

            image.verify()

        digest = hashlib.sha256(
            path.read_bytes()
        ).hexdigest()

        if digest in hashes:
            return (
                "Duplicate cover with ID "
                + str(hashes[digest])
            )

        hashes[digest] = game_id

    except Exception:
        return "Corrupted cover"

    return None


def main():

    start = time.monotonic()

    data = json.loads(
        CATALOG.read_text(encoding="utf-8")
    )

    games = (
        data["games"]
        if isinstance(data, dict)
        else data
    )

    ids = [int(g["id"]) for g in games]

    if len(ids) != len(set(ids)):
        raise RuntimeError(
            "Duplicate game IDs"
        )

    if not games:
        raise RuntimeError(
            "Empty catalog"
        )

    verified = []
    rejected = []
    corrected = []
    cover_errors = []

    hashes = {}

    with ThreadPoolExecutor(
        max_workers=WORKERS
    ) as executor:

        results = executor.map(
            verify_game,
            games
        )

        for index, pair in enumerate(
            results, 1
        ):

            result, game = pair

            if game is None:

                rejected.append(result)

            else:

                verified.append(game)

                if result["changes"]:
                    corrected.append(result)

                error = verify_cover(
                    game,
                    hashes
                )

                if error:

                    cover_errors.append({
                        "id": game["id"],
                        "name": game["name"],
                        "error": error
                    })

            if index % 100 == 0:

                print(
                    f"Checked: {index}/{len(games)}"
                    f" | Verified: {len(verified)}"
                    f" | Rejected: {len(rejected)}",
                    flush=True
                )

    save_json(OUTPUT, verified)

    report = {
        "total": len(games),
        "verified": len(verified),
        "rejected": len(rejected),
        "corrected": len(corrected),
        "cover_errors": len(cover_errors),
        "rejected_games": rejected,
        "corrected_games": corrected,
        "invalid_covers": cover_errors,
        "minutes": round(
            (time.monotonic() - start) / 60,
            1
        )
    }

    save_json(REPORT, report)

    print("========== VALIDATION ==========")
    print("Total:", len(games))
    print("Verified PS4:", len(verified))
    print("Rejected:", len(rejected))
    print("Corrected:", len(corrected))
    print("Cover errors:", len(cover_errors))

    if rejected or cover_errors:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
