import json
import time
from pathlib import Path
from datetime import date
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

from fetch_games import GENRES, api_get

PLATFORM_ID = 18
WORKERS = 4

HORROR_TAGS = {
    "horror",
    "survival-horror",
    "psychological-horror"
}


def load_json(path):
    return json.loads(
        Path(path).read_text(encoding="utf-8")
    )


def save_json(path, data):
    path = Path(path)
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


def parse_date(value):
    try:
        return date.fromisoformat(value)
    except (ValueError, TypeError):
        return None


def recheck(game):

    game_id = int(game["id"])

    result = {
        "id": game_id,
        "name": game.get("name", ""),
        "status": "review",
        "reason": ""
    }

    try:

        details = api_get(
            f"games/{game_id}"
        )

        if not details:
            result["reason"] = "RAWG unavailable"
            return result, game

        if details.get("id") != game_id:
            result["reason"] = "ID mismatch"
            return result, game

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
            result["reason"] = "PS4 platform missing"
            return result, game

        result["ps4_platform"] = True

        released = parse_date(
            platform.get("released_at")
        )

        original_release = parse_date(
            details.get("released")
        )

        result["platform_date"] = (
            released.isoformat()
            if released else None
        )

        result["original_date"] = (
            original_release.isoformat()
            if original_release else None
        )

        if details.get("tba"):
            result["reason"] = "Release unconfirmed"
            return result, game

        if released and released > date.today():
            result["reason"] = "Future release"
            return result, game

        if not released:
            result["reason"] = "Missing PS4 date"
            return result, game

        if released < date(2013, 11, 15):
            result["reason"] = (
                "Possible incorrect port date"
            )
            return result, game

        updated = dict(game)

        name = details.get("name", "").strip()

        if not name:
            result["reason"] = "Missing name"
            return result, game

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

        if not 0 <= rating <= 5:
            result["reason"] = "Invalid rating"
            return result, game

        updated.update({
            "name": name,
            "year": str(released.year),
            "rating": rating,
            "genres": list(dict.fromkeys(genres)),
            "tags": tags,
            "is_horror": horror,
            "ps4_verified": True,
            "ps4_release_date": released.isoformat()
        })

        result["status"] = "verified"
        result["reason"] = "Valid PS4 release"

        return result, updated

    except Exception as error:

        result["reason"] = (
            type(error).__name__
        )

        return result, game


def main():

    start = time.monotonic()

    source = load_json("games.json")

    games = (
        source["games"]
        if isinstance(source, dict)
        else source
    )

    verified = load_json(
        "games_verified.json"
    )

    report = load_json(
        "catalog_validation.json"
    )

    rejected_ids = {
        int(g["id"])
        for g in report["rejected_games"]
    }

    verified_ids = {
        int(g["id"])
        for g in verified
    }

    source_ids = [
        int(g["id"]) for g in games
    ]

    assert len(source_ids) == len(set(source_ids))
    assert len(verified_ids) == len(verified)
    assert not verified_ids.intersection(rejected_ids)
    assert set(source_ids) == verified_ids.union(
        rejected_ids
    )

    pending = [
        g for g in games
        if int(g["id"]) in rejected_ids
    ]

    recovered = []
    review = []
    review_games = []
    reasons = Counter()

    print("Original catalog:", len(games))
    print("Already verified:", len(verified))
    print("Rechecking:", len(pending))

    with ThreadPoolExecutor(
        max_workers=WORKERS
    ) as executor:

        for index, pair in enumerate(
            executor.map(recheck, pending), 1
        ):

            result, game = pair

            if result["status"] == "verified":
                recovered.append(game)
            else:
                review.append(result)
                review_games.append(game)
                reasons[result["reason"]] += 1

            if index % 50 == 0:
                print(
                    f"Checked: {index}/{len(pending)}"
                    f" | Recovered: {len(recovered)}"
                    f" | Review: {len(review)}",
                    flush=True
                )

    final_games = verified + recovered

    final_ids = [
        int(g["id"])
        for g in final_games
    ]

    assert len(final_ids) == len(set(final_ids))

    assert len(final_games) + len(review_games) == len(games)

    final_games.sort(
        key=lambda g: (
            g.get("name", "").casefold(),
            int(g["id"])
        )
    )

    save_json(
        "games_rechecked.json",
        final_games
    )

    save_json(
        "games_pending_review.json",
        review_games
    )

    save_json(
        "catalog_recheck_report.json",
        {
            "original": len(games),
            "previously_verified": len(verified),
            "recovered": len(recovered),
            "verified_total": len(final_games),
            "pending_review": len(review),
            "reasons": dict(reasons),
            "review": review,
            "minutes": round(
                (time.monotonic() - start) / 60,
                1
            )
        }
    )

    print("========== RECHECK ==========")
    print("Recovered:", len(recovered))
    print("Verified total:", len(final_games))
    print("Pending review:", len(review))

    for reason, count in reasons.most_common():
        print(f"{reason}: {count}")

    print("Original catalog preserved")


if __name__ == "__main__":
    main()
