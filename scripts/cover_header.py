from PIL import Image, ImageOps


def find_ps4_header(image):

    image = image.convert("RGB")

    width, height = image.size

    sample = image.resize((180, 270))

    rows = []

    for y in range(65):

        pixels = [
            sample.getpixel((x, y))
            for x in range(180)
        ]

        blue = sum(
            1 for r, g, b in pixels
            if b > 65
            and b > r * 1.3
            and b > g * 1.04
        )

        rows.append(blue / 180)

    candidates = []
    start = None

    for y, ratio in enumerate(rows + [0]):

        if ratio >= 0.48:

            if start is None:
                start = y

        elif start is not None:

            if y - start >= 7:
                candidates.append((start, y))

            start = None

    for top, bottom in candidates:

        if top > 38:
            continue

        region = sample.crop((
            0,
            top,
            100,
            bottom
        ))

        pixels = list(region.getdata())

        white = sum(
            1 for r, g, b in pixels
            if min(r, g, b) > 155
            and max(r, g, b) -
                min(r, g, b) < 65
        )

        ratio = white / max(1, len(pixels))

        if ratio < 0.008:
            continue

        return (
            int(top * height / 270),
            int(bottom * height / 270)
        )

    return None


def has_ps4_header(image):

    return find_ps4_header(image) is not None
          
