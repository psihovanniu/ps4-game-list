from pathlib import Path
from PIL import Image, ImageDraw
import math
import colorsys

OUTPUT = Path("assets/trophies")
OUTPUT.mkdir(parents=True, exist_ok=True)

SIZE = 256


def polygon(cx, cy, radius, sides, rotation=0):

    return [
        (
            cx + math.cos(
                rotation + i * math.tau / sides
            ) * radius,

            cy + math.sin(
                rotation + i * math.tau / sides
            ) * radius
        )
        for i in range(sides)
    ]


def create_icon(index):

    image = Image.new(
        "RGB",
        (SIZE, SIZE),
        (12, 12, 18)
    )

    draw = ImageDraw.Draw(image)

    hue = (index * 0.61803398875) % 1.0

    color = tuple(
        int(c * 255)
        for c in colorsys.hsv_to_rgb(
            hue, 0.55, 0.95
        )
    )

    if index == 99:
        color = (140, 201, 255)

    for radius in range(120, 0, -1):

        strength = (
            1 - radius / 120
        ) * 0.25

        shade = tuple(
            int(12 + c * strength)
            for c in color
        )

        draw.ellipse(
            (
                128 - radius,
                128 - radius,
                128 + radius,
                128 + radius
            ),
            fill=shade
        )

    sides = 5 + index % 4

    frame = polygon(
        128, 128, 105,
        sides,
        -math.pi / 2
    )

    draw.line(
        frame + [frame[0]],
        fill=color,
        width=4
    )

    inner = polygon(
        128, 128, 94,
        sides,
        -math.pi / 2
    )

    draw.line(
        inner + [inner[0]],
        fill=tuple(c // 2 for c in color),
        width=2
    )

    symbol = index % 10

    if symbol == 0:

        # Trophy
        draw.rounded_rectangle(
            (85, 65, 171, 135),
            radius=14,
            fill=color
        )

        draw.rectangle(
            (120, 130, 136, 176),
            fill=color
        )

        draw.rectangle(
            (88, 176, 168, 190),
            fill=color
        )

        draw.arc(
            (55, 70, 105, 130),
            70, 290,
            fill=color,
            width=8
        )

        draw.arc(
            (151, 70, 201, 130),
            -110, 110,
            fill=color,
            width=8
        )

    elif symbol == 1:

        # Star
        points = []

        for i in range(10):

            angle = (
                -math.pi / 2 +
                i * math.pi / 5
            )

            radius = 72 if i % 2 == 0 else 30

            points.append((
                128 + math.cos(angle) * radius,
                128 + math.sin(angle) * radius
            ))

        draw.polygon(points, fill=color)

    elif symbol == 2:

        # Eye
        draw.arc(
            (48, 80, 208, 176),
            180, 360,
            fill=color,
            width=8
        )

        draw.arc(
            (48, 80, 208, 176),
            0, 180,
            fill=color,
            width=8
        )

        draw.ellipse(
            (105, 105, 151, 151),
            fill=color
        )

    elif symbol == 3:

        # Diamond
        draw.polygon(
            [(128, 55), (196, 128),
             (128, 201), (60, 128)],
            fill=color
        )

        draw.line(
            [(128, 55), (128, 201)],
            fill=(245, 245, 255),
            width=3
        )

    elif symbol == 4:

        # Sword
        draw.polygon(
            [(128, 48), (145, 80),
             (139, 158), (117, 158),
             (111, 80)],
            fill=color
        )

        draw.rectangle(
            (91, 150, 165, 163),
            fill=color
        )

        draw.rectangle(
            (120, 163, 136, 198),
            fill=color
        )

    elif symbol == 5:

        # Clock
        draw.ellipse(
            (61, 61, 195, 195),
            outline=color,
            width=9
        )

        draw.line(
            [(128, 80), (128, 128),
             (160, 146)],
            fill=color,
            width=8
        )

    elif symbol == 6:

        # Book
        draw.rounded_rectangle(
            (65, 75, 191, 181),
            radius=8,
            outline=color,
            width=7
        )

        draw.line(
            [(128, 75), (128, 181)],
            fill=color,
            width=5
        )

        for y in range(100, 160, 20):

            draw.line(
                [(80, y), (114, y)],
                fill=color,
                width=4
            )

            draw.line(
                [(142, y), (176, y)],
                fill=color,
                width=4
            )

    elif symbol == 7:

        # Crown
        draw.polygon(
            [(60, 85), (98, 120),
             (128, 65), (158, 120),
             (196, 85), (180, 175),
             (76, 175)],
            fill=color
        )

    elif symbol == 8:

        # Flame
        draw.polygon(
            [(128, 48), (150, 100),
             (175, 85), (190, 145),
             (170, 185), (128, 205),
             (85, 185), (66, 145),
             (100, 100)],
            fill=color
        )

        draw.polygon(
            [(128, 120), (150, 165),
             (128, 185), (106, 165)],
            fill=(245, 245, 255)
        )

    else:

        # Orbital symbol
        for offset in range(3):

            points = polygon(
                128, 128,
                60 + offset * 10,
                3,
                index * 0.2 + offset
            )

            draw.line(
                points + [points[0]],
                fill=color,
                width=5
            )

    # Individual decorative details.

    count = 3 + index // 10

    for i in range(count):

        angle = (
            i * math.tau / count +
            index * 0.07
        )

        x = 128 + math.cos(angle) * 112
        y = 128 + math.sin(angle) * 112

        draw.ellipse(
            (x - 3, y - 3, x + 3, y + 3),
            fill=color
        )

    image.save(
        OUTPUT / f"{index:03d}.jpg",
        quality=95,
        subsampling=0
    )


def main():

    for index in range(100):
        create_icon(index)

    files = sorted(OUTPUT.glob("*.jpg"))

    assert len(files) == 100

    for path in files:

        with Image.open(path) as image:

            assert image.size == (256, 256)
            image.verify()

    print("========== TROPHIES ==========")
    print("Generated:", len(files))
    print("Resolution: 256x256")
    print("========== READY ==========")


if __name__ == "__main__":
    main()
  
