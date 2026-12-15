import json
from pathlib import Path
from PIL import Image, ImageOps, ImageDraw

CATALOG = Path("games_final.json")
REPORT = Path("cover_validation.json")
COVERS = Path("covers_v1")
OUTPUT = Path("final_cover_audit")

BATCH_SIZE = 24
COLUMNS = 4
CELL_WIDTH = 340
CELL_HEIGHT = 270


def load_json(path):
    return json.loads(
        path.read_text(encoding="utf-8")
    )


def save_json(path, data):
    path.write_text(
        json.dumps(
            data,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )


def cover(game_id):
    path = COVERS / f"{game_id}.jpg"

    with Image.open(path) as image:
        return ImageOps.contain(
            image.convert("RGB"),
            (150, 225)
        )


def create_sheet(pairs, number):

    rows = (
        len(pairs) + COLUMNS - 1
    ) // COLUMNS

    sheet = Image.new(
        "RGB",
        (
            COLUMNS * CELL_WIDTH,
            rows * CELL_HEIGHT
        ),
        (18, 18, 26)
    )

    draw = ImageDraw.Draw(sheet)

    for index, pair in enumerate(pairs):

        x = (
            index % COLUMNS
        ) * CELL_WIDTH

        y = (
            index // COLUMNS
        ) * CELL_HEIGHT

        first = pair["first"]
        second = pair["second"]

        first_id = int(first["id"])
        second_id = int(second["id"])

        draw.rectangle(
            (
                x + 3,
                y + 3,
                x + CELL_WIDTH - 3,
                y + CELL_HEIGHT - 3
            ),
            fill=(35, 35, 48)
        )

        sheet.paste(
            cover(first_id),
            (x + 12, y + 8)
        )

        sheet.paste(
            cover(second_id),
            (x + 178, y + 8)
        )

        draw.text(
            (x + 12, y + 237),
            f"ID: {first_id}",
            fill=(255, 255, 255)
        )

        draw.text(
            (x + 178, y + 237),
            f"ID: {second_id}",
            fill=(255, 255, 255)
        )

        distance = pair["full_distance"]
        center = pair["center_distance"]

        draw.text(
            (x + 12, y + 252),
            f"Distance: {distance} / {center}",
            fill=(185, 185, 205)
        )

    path = OUTPUT / f"sheet_{number:03d}.jpg"

    sheet.save(
        path,
        quality=88,
        optimize=True
    )


def main():

    OUTPUT.mkdir(
        parents=True,
        exist_ok=True
    )

    games = load_json(CATALOG)
    report = load_json(REPORT)

    by_id = {
        int(g["id"]): g
        for g in games
    }

    missing = [
        game_id
        for game_id in by_id
        if not (
            COVERS / f"{game_id}.jpg"
        ).is_file()
    ]

    if missing:

        save_json(
            OUTPUT / "missing_covers.json",
            missing
        )

        raise RuntimeError(
            f"Missing covers: {len(missing)}"
        )

    pairs = []

    for pair in report["similar"]:

        first_id = int(
            pair["first"]["id"]
        )

        second_id = int(
            pair["second"]["id"]
        )

        if first_id not in by_id:
            continue

        if second_id not in by_id:
            continue

        pairs.append(pair)

    pairs.sort(
        key=lambda pair: (
            pair["full_distance"],
            pair["center_distance"]
        )
    )

    strong_matches = [
        pair for pair in pairs
        if pair["full_distance"] == 0
        and pair["center_distance"] == 0
    ]

    save_json(
        OUTPUT / "similar_pairs.json",
        pairs
    )

    save_json(
        OUTPUT / "strong_matches.json",
        strong_matches
    )

    sheets = 0

    for start in range(
        0,
        len(pairs),
        BATCH_SIZE
    ):

        batch = pairs[
            start:start + BATCH_SIZE
        ]

        sheets += 1

        create_sheet(
            batch,
            sheets
        )

        print(
            f"Created sheet {sheets}",
            flush=True
        )

    summary = {
        "catalog_games": len(games),
        "original_similar_pairs": len(
            report["similar"]
        ),
        "remaining_similar_pairs": len(pairs),
        "strong_matches": len(strong_matches),
        "missing_covers": len(missing),
        "comparison_sheets": sheets
    }

    save_json(
        OUTPUT / "audit_summary.json",
        summary
    )

    print("========== COVER AUDIT ==========")

    for key, value in summary.items():
        print(f"{key}: {value}")

    print("Original covers preserved")


if __name__ == "__main__":
    main()
