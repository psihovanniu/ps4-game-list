import json
import hashlib

from pathlib import Path
from PIL import Image, ImageOps, ImageDraw, ImageFont

COVERS = Path("covers")
IMAGES = Path("images")
OUTPUT = Path("styled_covers")

WIDTH = 300
HEIGHT = 450
HEADER = 46

FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

OUTPUT.mkdir(exist_ok=True)


def open_image(path):

    with Image.open(path) as image:
        return ImageOps.exif_transpose(
            image
        ).convert("RGB")


def has_ps4_header(image):

    sample = image.crop((
        0, 0,
        image.width,
        max(1, int(image.height * 0.09))
    )).resize((60, 10))

    pixels = list(sample.getdata())

    blue = sum(
        1 for r, g, b in pixels
        if b > 90
        and b > r * 1.5
        and b > g * 1.15
    )

    white = sum(
        1 for r, g, b in pixels
        if min(r, g, b) > 200
    )

    return (
        blue / len(pixels) > 0.65
        and white / len(pixels) > 0.025
    )


def is_old_fallback(image):

    sample = image.resize((300, 450))

    pixels = list(
        sample.crop((0, 330, 300, 410))
        .getdata()
    )

    matching = sum(
        1 for r, g, b in pixels
        if abs(r - 20) < 12
        and abs(g - 17) < 12
        and abs(b - 30) < 12
    )

    return matching / len(pixels) > 0.65


def remove_black_borders(image):

    gray = image.convert("L")

    mask = gray.point(
        lambda p: 255 if p > 15 else 0
    )

    box = mask.getbbox()

    if box:

        left, top, right, bottom = box

        if (
            right - left > image.width * 0.5
            and bottom - top > image.height * 0.5
        ):
            return image.crop(box)

    return image


def wrap_title(draw, text, font, max_width):

    lines = []
    current = ""

    for word in text.split():

        candidate = (
            current + " " + word
        ).strip()

        if draw.textlength(
            candidate, font=font
        ) <= max_width:

            current = candidate

        else:

            if current:
                lines.append(current)

            current = ""

            for char in word:

                candidate = current + char

                if draw.textlength(
                    candidate, font=font
                ) > max_width:

                    if current:
                        lines.append(current)

                    current = char

                else:
                    current = candidate

    if current:
        lines.append(current)

    return lines


def add_title(image, name):

    overlay = Image.new(
        "RGBA",
        image.size,
        (0, 0, 0, 0)
    )

    gradient = ImageDraw.Draw(overlay)

    start = HEIGHT - 185

    for y in range(start, HEIGHT):

        alpha = int(
            235 * (y - start)
            / (HEIGHT - start)
        )

        gradient.line(
            (0, y, WIDTH, y),
            fill=(0, 0, 0, alpha)
        )

    image = Image.alpha_composite(
        image.convert("RGBA"),
        overlay
    ).convert("RGB")

    draw = ImageDraw.Draw(image)

    for size in range(32, 13, -1):

        font = ImageFont.truetype(
            FONT, size
        )

        lines = wrap_title(
            draw, name, font, WIDTH - 32
        )

        if len(lines) * (size + 7) <= 135:
            break

    if len(lines) > 6:

        lines = lines[:6]

        lines[-1] = lines[-1][:15] + "..."

    line_height = size + 7

    y = HEIGHT - 20 - (
        len(lines) * line_height
    )

    for line in lines:

        draw.text(
            (WIDTH // 2, y),
            line,
            font=font,
            fill="white",
            stroke_width=1,
            stroke_fill="black",
            anchor="mt"
        )

        y += line_height

    return image


def add_header(image):

    draw = ImageDraw.Draw(image)

    for y in range(HEADER):

        ratio = y / HEADER

        color = (
            int(5 + ratio * 5),
            int(48 + ratio * 25),
            int(135 + ratio * 30)
        )

        draw.line(
            (0, y, WIDTH, y),
            fill=color
        )

    font = ImageFont.truetype(
        FONT, 30
    )

    draw.text(
        (18, 6),
        "PS4",
        font=font,
        fill="white"
    )

    draw.line(
        (0, HEADER - 1, WIDTH, HEADER - 1),
        fill=(85, 150, 230),
        width=1
    )

    return image


def style_cover(game):

    game_id = game["id"]
    name = game["name"]

    original = COVERS / f"{game_id}.jpg"
    background = IMAGES / f"{game_id}.jpg"

    source = open_image(original)

    if has_ps4_header(source):

        return (
            source.resize(
                (WIDTH, HEIGHT),
                Image.Resampling.LANCZOS
            ),
            "existing_ps4"
        )

    fallback = is_old_fallback(source)

    if fallback:

        if background.is_file():

            try:
                source = open_image(background)

            except Exception:
                source = source.crop((
                    0, 0,
                    source.width,
                    int(source.height * 0.6)
                ))

        else:

            source = source.crop((
                0, 0,
                source.width,
                int(source.height * 0.6)
            ))

    source = remove_black_borders(source)

    artwork = ImageOps.fit(
        source,
        (WIDTH, HEIGHT - HEADER),
        method=Image.Resampling.LANCZOS,
        centering=(0.5, 0.45)
    )

    result = Image.new(
        "RGB",
        (WIDTH, HEIGHT)
    )

    result.paste(
        artwork,
        (0, HEADER)
    )

    if fallback:
        result = add_title(result, name)

    result = add_header(result)

    return (
        result,
        "redesigned" if fallback else "styled"
    )


def main():

    games = json.loads(
        Path("games.json").read_text(
            encoding="utf-8"
        )
    )

    if isinstance(games, dict):
        games = games["games"]

    report = []
    used = set()

    print("========== PS4 COVER DESIGN ==========")

    for index, game in enumerate(games, 1):

        game_id = game["id"]

        result, source = style_cover(game)

        target = OUTPUT / f"{game_id}.jpg"

        result.save(
            target,
            format="JPEG",
            quality=92,
            subsampling=0
        )

        digest = hashlib.sha256(
            target.read_bytes()
        ).hexdigest()

        if digest in used:

            result = add_title(
                result, game["name"]
            )

            result.save(
                target,
                format="JPEG",
                quality=92,
                subsampling=0
            )

            digest = hashlib.sha256(
                target.read_bytes()
            ).hexdigest()

        if digest in used:
            raise RuntimeError(
                f"Duplicate styled cover: {game_id}"
            )

        used.add(digest)

        with Image.open(target) as check:

            assert check.size == (WIDTH, HEIGHT)

            check.verify()

        report.append({
            "id": game_id,
            "name": game["name"],
            "source": source
        })

        if index % 100 == 0:

            print(
                f"Styled: {index}/{len(games)}",
                flush=True
            )

    Path("cover_style_report.json").write_text(
        json.dumps(
            report,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    print("========== COMPLETE ==========")
    print(f"Covers: {len(report)}")
    print(f"Unique: {len(used)}")
    print(f"Output: {OUTPUT}")
    print("Original covers unchanged")


if __name__ == "__main__":
    main()
  
