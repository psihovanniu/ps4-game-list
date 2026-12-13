import json
import hashlib
import shutil
import colorsys

from pathlib import Path
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

from PIL import Image, ImageOps, ImageDraw

from style_covers import add_header, add_title
from cover_header import has_ps4_header

OLD = Path("styled_covers")
RAW = Path("covers")
IMAGES = Path("images")
OUTPUT = Path("covers_v1")

SIZE = (300, 450)
HEADER = 46
WORKERS = 12

OUTPUT.mkdir(parents=True, exist_ok=True)


def open_image(path):

    with Image.open(path) as image:

        return ImageOps.exif_transpose(
            image
        ).convert("RGB")


def valid(path):

    try:

        with Image.open(path) as image:
            image.verify()

        return True

    except Exception:

        return False


def fingerprint(path):

    return hashlib.sha256(
        path.read_bytes()
    ).hexdigest()


def trim_borders(image):

    width, height = image.size
    pixels = image.load()

    def dark_row(y):

        return sum(
            max(pixels[x, y]) <= 18
            for x in range(width)
        ) / width >= 0.99

    def dark_column(x):

        return sum(
            max(pixels[x, y]) <= 18
            for y in range(height)
        ) / height >= 0.99

    left = 0
    right = width
    top = 0
    bottom = height

    while (
        top < height * 0.18
        and dark_row(top)
    ):
        top += 1

    while (
        bottom > height * 0.82
        and dark_row(bottom - 1)
    ):
        bottom -= 1

    while (
        left < width * 0.18
        and dark_column(left)
    ):
        left += 1

    while (
        right > width * 0.82
        and dark_column(right - 1)
    ):
        right -= 1

    if right <= left or bottom <= top:
        return image

    return image.crop(
        (left, top, right, bottom)
    )


def fit_cover(image):

    return ImageOps.fit(
        image,
        SIZE,
        method=Image.Resampling.LANCZOS
    )


def save_cover(image, path):

    image.save(
        path,
        format="JPEG",
        quality=95,
        subsampling=0
    )


def title_only(game):

    game_id = int(game["id"])

    hue = (
        game_id * 0.61803398875
    ) % 1.0

    color = colorsys.hsv_to_rgb(
        hue, 0.55, 0.65
    )

    image = Image.new("RGB", SIZE)

    draw = ImageDraw.Draw(image)

    for y in range(450):

        progress = y / 449

        shade = tuple(
            int(
                12 + c * 180 *
                (1.0 - progress * 0.8)
            )
            for c in color
        )

        draw.line(
            (0, y, 299, y),
            fill=shade
        )

    image = add_title(
        image,
        game["name"]
    )

    return add_header(image)


def create_fallback(game):

    game_id = game["id"]

    background = (
        IMAGES / f"{game_id}.jpg"
    )

    if not valid(background):

        return (
            title_only(game),
            "title_only"
        )

    try:

        source = trim_borders(
            open_image(background)
        )

        artwork = ImageOps.fit(
            source,
            (300, 450 - HEADER),
            method=Image.Resampling.LANCZOS,
            centering=(0.5, 0.45)
        )

        result = Image.new(
            "RGB", SIZE
        )

        result.paste(
            artwork,
            (0, HEADER)
        )

        result = add_title(
            result,
            game["name"]
        )

        return (
            add_header(result),
            "new_artwork"
        )

    except Exception:

        return (
            title_only(game),
            "title_only"
        )


def process(game):

    game_id = int(game["id"])

    old = OLD / f"{game_id}.jpg"
    raw = RAW / f"{game_id}.jpg"

    target = OUTPUT / f"{game_id}.jpg"
    temporary = OUTPUT / f"{game_id}.tmp"

    if old.exists():

        if not valid(old):

            raise RuntimeError(
                f"Damaged original V2: {game_id}"
            )

        original = open_image(old)

        cropped = trim_borders(original)

        if (
            cropped.size == original.size
            and original.size == SIZE
        ):

            shutil.copy2(
                old, temporary
            )

            source = "v2_preserved"

        else:

            save_cover(
                fit_cover(cropped),
                temporary
            )

            source = "v2_trimmed"

    elif valid(raw):

        try:

            image = trim_borders(
                open_image(raw)
            )

            if has_ps4_header(image):

                result = fit_cover(image)

                source = "new_ps4"

            else:

                artwork = ImageOps.fit(
                    image,
                    (300, 450 - HEADER),
                    method=Image.Resampling.LANCZOS
                )

                result = Image.new(
                    "RGB", SIZE
                )

                result.paste(
                    artwork,
                    (0, HEADER)
                )

                result = add_header(result)

                source = "new_styled"

        except Exception:

            result, source = create_fallback(
                game
            )

        save_cover(result, temporary)

    else:

        result, source = create_fallback(
            game
        )

        save_cover(result, temporary)

    with Image.open(temporary) as image:

        assert image.size == SIZE

        image.verify()

    temporary.replace(target)

    return {
        "id": game_id,
        "name": game["name"],
        "source": source
    }


def main():

    data = json.loads(
        Path("games.json").read_text(
            encoding="utf-8"
        )
    )

    games = (
        data["games"]
        if isinstance(data, dict)
        else data
    )

    ids = [
        int(game["id"])
        for game in games
    ]

    assert len(ids) == len(set(ids))

    game_map = {
        int(game["id"]): game
        for game in games
    }

    old_files = {

        path.name: fingerprint(path)

        for path in OLD.glob("*.jpg")
    }

    assert len(old_files) >= 2000, (
        "Original V2 cache is missing"
    )

    old_ids = {

        int(Path(name).stem)

        for name in old_files
    }

    assert old_ids.issubset(set(ids)), (
        "Original games missing"
    )

    print("========== PS4 COVERS 1.0 ==========")
    print("Games:", len(games))
    print("Original V2:", len(old_files))
    print("Workers:", WORKERS)

    report = []

    with ThreadPoolExecutor(
        max_workers=WORKERS
    ) as executor:

        for index, item in enumerate(
            executor.map(process, games),
            1
        ):

            report.append(item)

            if index % 100 == 0:

                print(
                    f"Processed: {index}/{len(games)}",
                    flush=True
                )

    # Check original covers first.
    # New covers must never replace old ones.

    report.sort(
        key=lambda item: (
            item["id"] not in old_ids,
            item["id"]
        )
    )

    hashes = {}
    repaired = 0

    for item in report:

        game_id = item["id"]

        path = OUTPUT / f"{game_id}.jpg"

        digest = fingerprint(path)

        if digest in hashes:

            if game_id in old_ids:

                raise RuntimeError(
                    "Duplicate original V2 covers"
                )

            game = game_map[game_id]

            result = title_only(game)

            save_cover(result, path)

            digest = fingerprint(path)

            if digest in hashes:

                raise RuntimeError(
                    f"Unresolved duplicate: {game_id}"
                )

            item["source"] = "duplicate_repaired"

            repaired += 1

        hashes[digest] = game_id

    # Verify every original V2 file.

    for name, digest in old_files.items():

        assert fingerprint(
            OLD / name
        ) == digest, (
            f"Original changed: {name}"
        )

    # Verify every output cover.

    for game_id in ids:

        path = OUTPUT / f"{game_id}.jpg"

        with Image.open(path) as image:

            assert image.size == SIZE

            image.verify()

    counts = Counter(
        item["source"]
        for item in report
    )

    Path("covers_v1_report.json").write_text(

        json.dumps(
            {
                "total": len(report),
                "unique": len(hashes),
                "original_v2": len(old_files),
                "duplicates_repaired": repaired,
                "sources": dict(counts),
                "covers": report
            },
            ensure_ascii=False,
            indent=2
        ),

        encoding="utf-8"
    )

    print("========== RESULTS ==========")

    for source, count in counts.items():

        print(f"{source}: {count}")

    print("Total:", len(report))
    print("Unique:", len(hashes))
    print("Duplicates repaired:", repaired)
    print("Original V2 files unchanged")

    assert len(report) == len(games)
    assert len(hashes) == len(games)

    print("========== READY ==========")


if __name__ == "__main__":
    main()
        
