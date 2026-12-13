import json
import hashlib
import shutil

from pathlib import Path
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

from PIL import Image, ImageOps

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

        count = sum(
            max(pixels[x, y]) <= 18
            for x in range(width)
        )

        return count / width >= 0.99

    def dark_column(x):

        count = sum(
            max(pixels[x, y]) <= 18
            for y in range(height)
        )

        return count / height >= 0.99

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
        method=Image.Resampling.LANCZOS,
        centering=(0.5, 0.5)
    )


def create_fallback(game):

    game_id = game["id"]

    background = IMAGES / f"{game_id}.jpg"

    if not valid(background):

        raise RuntimeError(
            f"Missing artwork: {game_id}"
        )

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
        "RGB",
        SIZE,
        (12, 12, 18)
    )

    result.paste(
        artwork,
        (0, HEADER)
    )

    result = add_title(
        result,
        game["name"]
    )

    return add_header(result)


def process(game):

    game_id = int(game["id"])

    old = OLD / f"{game_id}.jpg"
    raw = RAW / f"{game_id}.jpg"

    target = OUTPUT / f"{game_id}.jpg"

    temporary = OUTPUT / f"{game_id}.tmp"

    if old.exists():

        if not valid(old):

            raise RuntimeError(
                f"Damaged V2 cover: {game_id}"
            )

        original = open_image(old)

        cropped = trim_borders(original)

        if (
            cropped.size == original.size
            and original.size == SIZE
        ):

            shutil.copy2(old, temporary)

            source = "v2_preserved"

        else:

            result = fit_cover(cropped)

            result.save(
                temporary,
                format="JPEG",
                quality=95,
                subsampling=0
            )

            source = "v2_trimmed"

    elif valid(raw):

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

        result.save(
            temporary,
            format="JPEG",
            quality=92,
            subsampling=0
        )

    else:

        result = create_fallback(game)

        result.save(
            temporary,
            format="JPEG",
            quality=92,
            subsampling=0
        )

        source = "new_artwork"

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
        "Original games missing from catalog"
    )

    print("========== COVER PROCESSING ==========")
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

    hashes = {}

    duplicates = []

    for game in report:

        path = OUTPUT / f"{game['id']}.jpg"

        digest = fingerprint(path)

        if digest in hashes:

            duplicates.append({
                "first": hashes[digest],
                "second": game["id"],
                "name": game["name"]
            })

        else:

            hashes[digest] = game["id"]

    for name, digest in old_files.items():

        assert fingerprint(
            OLD / name
        ) == digest, (
            f"Original cover changed: {name}"
        )

    counts = Counter(
        game["source"]
        for game in report
    )

    Path("covers_v1_report.json").write_text(

        json.dumps(
            {
                "total": len(report),
                "sources": dict(counts),
                "duplicates": duplicates,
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
    print("Duplicates:", len(duplicates))
    print("Original V2 files unchanged")

    assert len(report) == len(games)

    if duplicates:

        raise RuntimeError(
            "Duplicate covers require repair"
        )

    print("========== READY ==========")


if __name__ == "__main__":
    main()
  
