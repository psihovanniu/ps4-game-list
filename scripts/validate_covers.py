import json
import hashlib

from pathlib import Path
from PIL import Image, ImageOps

CATALOG = Path("games.json")
COVERS = Path("covers_v1")
REPORT = Path("cover_validation.json")

THRESHOLD = 5


def visual_hash(image):

    image = ImageOps.grayscale(image)

    image = image.resize(
        (9, 8),
        Image.Resampling.LANCZOS
    )

    pixels = list(image.getdata())

    result = 0

    for y in range(8):

        for x in range(8):

            index = y * 9 + x

            result <<= 1

            if pixels[index] > pixels[index + 1]:
                result |= 1

    return result


def distance(first, second):

    return (first ^ second).bit_count()


def fingerprint(path):

    with Image.open(path) as source:

        image = ImageOps.exif_transpose(
            source
        ).convert("RGB")

        if image.size != (300, 450):

            raise ValueError(
                "Invalid image size"
            )

        # Ignore the common PS4 header.

        artwork = image.crop(
            (0, 46, 300, 450)
        )

        full_hash = visual_hash(
            artwork
        )

        # Ignore the lower title area.

        center = artwork.crop(
            (15, 15, 285, 310)
        )

        center_hash = visual_hash(
            center
        )

        pixel_hash = hashlib.sha256(
            artwork.tobytes()
        ).hexdigest()

        return (
            full_hash,
            center_hash,
            pixel_hash
        )


def main():

    data = json.loads(
        CATALOG.read_text(
            encoding="utf-8"
        )
    )

    games = (
        data["games"]
        if isinstance(data, dict)
        else data
    )

    if not games:

        raise RuntimeError(
            "Empty catalog"
        )

    records = []

    invalid = []
    exact = []
    similar = []

    known = {}

    for index, game in enumerate(
        games, 1
    ):

        game_id = int(game["id"])

        name = game.get(
            "name", ""
        )

        path = COVERS / f"{game_id}.jpg"

        try:

            full, center, pixels = (
                fingerprint(path)
            )

        except Exception as error:

            invalid.append({
                "id": game_id,
                "name": name,
                "error": type(error).__name__
            })

            continue

        record = {
            "id": game_id,
            "name": name
        }

        if pixels in known:

            exact.append({
                "first": known[pixels],
                "second": record
            })

        else:

            known[pixels] = record

        records.append((
            record,
            full,
            center,
            pixels
        ))

        if index % 100 == 0:

            print(
                f"Loaded: {index}/{len(games)}",
                flush=True
            )

    total = len(records)

    for i in range(total):

        first, full_a, center_a, pixels_a = (
            records[i]
        )

        for j in range(i + 1, total):

            second, full_b, center_b, pixels_b = (
                records[j]
            )

            if pixels_a == pixels_b:
                continue

            full_distance = distance(
                full_a, full_b
            )

            if full_distance > THRESHOLD:
                continue

            center_distance = distance(
                center_a, center_b
            )

            if center_distance > THRESHOLD:
                continue

            similar.append({
                "first": first,
                "second": second,
                "full_distance": full_distance,
                "center_distance": center_distance
            })

        if (i + 1) % 500 == 0:

            print(
                f"Compared: {i + 1}/{total}",
                flush=True
            )

    similar.sort(
        key=lambda item: (
            item["full_distance"]
            + item["center_distance"]
        )
    )

    report = {
        "total_games": len(games),
        "checked_covers": total,
        "invalid_count": len(invalid),
        "exact_duplicates": len(exact),
        "suspected_duplicates": len(similar),
        "invalid": invalid,
        "exact": exact,
        "similar": similar
    }

    REPORT.write_text(
        json.dumps(
            report,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    print("========== RESULTS ==========")
    print("Games:", len(games))
    print("Checked:", total)
    print("Invalid:", len(invalid))
    print("Exact duplicates:", len(exact))
    print("Similar covers:", len(similar))
    print("Report:", REPORT)

    if invalid or exact:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
