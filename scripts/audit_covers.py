
import json
import hashlib

from pathlib import Path
from collections import defaultdict
from PIL import Image, ImageOps

CATALOG = Path("games.json")
COVERS = Path("covers")
REPORT = Path("cover_audit.json")

SIMILARITY_LIMIT = 4


def exact_hash(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def visual_hash(path):
    with Image.open(path) as image:
        image = ImageOps.grayscale(image)

        image = image.resize(
            (9, 8),
            Image.Resampling.LANCZOS
        )

        pixels = list(image.getdata())

    result = 0

    for y in range(8):
        for x in range(8):
            left = pixels[y * 9 + x]
            right = pixels[y * 9 + x + 1]

            result = (result << 1) | int(left > right)

    return result


def distance(first, second):
    return bin(first ^ second).count("1")


def main():
    if not CATALOG.is_file():
        raise SystemExit("ERROR: games.json not found")

    if not COVERS.is_dir():
        raise SystemExit("ERROR: covers directory not found")

    with CATALOG.open(encoding="utf-8") as file:
        games = json.load(file)

    if isinstance(games, dict):
        games = games.get("games", [])

    hashes = defaultdict(list)
    checked = []
    missing = []
    damaged = []
    similar = []

    print("========== COVER AUDIT ==========")
    print(f"Games: {len(games)}")

    for index, game in enumerate(games, 1):

        game_id = game["id"]
        name = game.get("name", "")
        path = COVERS / f"{game_id}.jpg"

        info = {
            "id": game_id,
            "name": name,
            "year": game.get("year"),
            "cover": str(path)
        }

        if not path.is_file():
            missing.append(info)
            continue

        try:
            exact = exact_hash(path)
            visual = visual_hash(path)

            hashes[exact].append(info)

            checked.append({
                **info,
                "exact": exact,
                "visual": visual
            })

        except Exception as error:
            damaged.append({
                **info,
                "error": str(error)
            })

        if index % 100 == 0:
            print(
                f"Checked: {index}/{len(games)}",
                flush=True
            )

    duplicates = [
        group
        for group in hashes.values()
        if len({item["id"] for item in group}) > 1
    ]

    print("Checking visually similar covers...")

    for i, first in enumerate(checked):

        for second in checked[i + 1:]:

            if first["id"] == second["id"]:
                continue

            if first["exact"] == second["exact"]:
                continue

            score = distance(
                first["visual"],
                second["visual"]
            )

            if score <= SIMILARITY_LIMIT:

                similar.append({
                    "first": {
                        "id": first["id"],
                        "name": first["name"],
                        "year": first["year"]
                    },
                    "second": {
                        "id": second["id"],
                        "name": second["name"],
                        "year": second["year"]
                    },
                    "distance": score
                })

    report = {
        "total_games": len(games),
        "checked_covers": len(checked),
        "duplicate_groups": duplicates,
        "similar_covers": similar,
        "missing_covers": missing,
        "damaged_covers": damaged
    }

    REPORT.write_text(
        json.dumps(
            report,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    print("\n========== DUPLICATES ==========")

    for group in duplicates:

        print("\nIdentical covers:")

        for game in group:
            print(
                f"  {game['id']} | "
                f"{game['name']} | "
                f"{game['year']}"
            )

    print("\n========== RESULTS ==========")
    print(f"Checked: {len(checked)}")
    print(f"Duplicate groups: {len(duplicates)}")
    print(f"Similar pairs: {len(similar)}")
    print(f"Missing: {len(missing)}")
    print(f"Damaged: {len(damaged)}")
    print(f"Report: {REPORT}")
    print("No files deleted or replaced.")


if __name__ == "__main__":
    main()
          
