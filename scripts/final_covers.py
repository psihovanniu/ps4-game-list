
import os
import json
import time
import textwrap

from pathlib import Path
from PIL import Image, ImageOps, ImageDraw, ImageFont
from concurrent.futures import ThreadPoolExecutor, as_completed

# Используем функции предыдущего сборщика
source = Path("scripts/recover_covers.py").read_text(
    encoding="utf-8"
)

exec(source.split("\nmissing = []")[0])

LIMIT = int(os.getenv("FINAL_LIMIT", "100"))
WORKERS = 6

ALIASES.update({
    "Grand Theft Auto: San Andreas": [
        "Grand Theft Auto: San Andreas - The Definitive Edition"
    ],
    "Hitman: Absolution": [
        "Hitman Absolution"
    ],
    "Assassin's Creed Revelations": [
        "Assassin's Creed: Revelations"
    ],
    "S.T.A.L.K.E.R.: Shadow of Chernobyl": [
        "S.T.A.L.K.E.R.: Shadow of Chornobyl"
    ],
    "S.T.A.L.K.E.R.: Call of Pripyat": [
        "S.T.A.L.K.E.R.: Call of Prypiat"
    ],
    "S.T.A.L.K.E.R.: Clear Sky": [
        "S.T.A.L.K.E.R. Clear Sky"
    ],
    "NieR:Automata Game of the YoRHa Edition": [
        "NieR:Automata"
    ],
    "Fahrenheit: Indigo Prophecy Remastered": [
        "Fahrenheit Indigo Prophecy Remastered"
    ],
    "Turok: Dinosaur Hunter": [
        "Turok"
    ],
    "Warface": [
        "Warface: Clutch"
    ],
    "Trüberbrook – A Nerd Saves the World": [
        "Truberbrook",
        "Trüberbrook"
    ],
    "Distrust": [
        "Distrust: Polar Survival"
    ],
    "Hover: Revolt Of Gamers": [
        "Hover"
    ],
    "RIVE: Wreck, Hack, Die, Retry!": [
        "RIVE"
    ],
    "Steredenn": [
        "Steredenn: Binary Stars"
    ],
    "Genshin Impact": [
        "Genshin Impact"
    ],
    "ROBLOX": [
        "Roblox"
    ]
})

META = COVERS / "cover_sources.json"

try:
    metadata = json.loads(
        META.read_text(encoding="utf-8")
    )
except Exception:
    metadata = {}


def get_font(size):
    paths = [
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf"
    ]

    for path in paths:
        if Path(path).exists():
            return ImageFont.truetype(path, size)

    return ImageFont.load_default()


def make_card(game, target):
    background = Path("images") / f'{game["id"]}.jpg'

    card = Image.new("RGB", (300, 450), (20, 17, 30))
    source = "placeholder"

    if background.exists():
        try:
            with Image.open(background) as img:
                artwork = ImageOps.fit(
                    img.convert("RGB"),
                    (300, 300)
                )
                card.paste(artwork, (0, 0))
                source = "rawg_card"
        except Exception:
            pass

    card = card.convert("RGBA")
    overlay = Image.new("RGBA", card.size)
    draw = ImageDraw.Draw(overlay)

    for y in range(450):
        alpha = int(
            230 * min(1, max(0, (y - 130) / 190))
        )
        draw.line(
            (0, y, 300, y),
            fill=(15, 12, 24, alpha)
        )

    card = Image.alpha_composite(card, overlay)
    draw = ImageDraw.Draw(card)

    name = game["name"]

    for size in range(29, 13, -1):
        font = get_font(size)
        lines = []
        current = ""

        for word in name.split():
            test = (current + " " + word).strip()

            if draw.textlength(test, font=font) <= 264:
                current = test
            else:
                if current:
                    lines.append(current)
                current = word

        if current:
            lines.append(current)

        if len(lines) <= 5 and all(
            draw.textlength(line, font=font) <= 264
            for line in lines
        ):
            break
    else:
        lines = textwrap.wrap(name, width=22)[:6]
        font = get_font(14)
        size = 14

    height = len(lines) * (size + 5)
    y = 365 - height // 2

    for line in lines:
        draw.text(
            (150, y),
            line,
            font=font,
            fill="white",
            anchor="mt"
        )
        y += size + 5

    draw.rectangle(
        (18, 409, 282, 412),
        fill=(139, 92, 246)
    )

    draw.text(
        (150, 429),
        "PS4 LIBRARY",
        font=get_font(12),
        fill=(185, 175, 205),
        anchor="mm"
    )

    temp = target.with_suffix(".tmp")

    card.convert("RGB").save(
        temp,
        format="JPEG",
        quality=88
    )

    temp.replace(target)

    return source


def final_recover(game):
    name = game["name"]
    target = COVERS / f'{game["id"]}.jpg'

    variants = ALIASES.get(name, [])

    for variant in variants:
        if variant == name:
            continue

        if steam_cover(variant, target):
            return game, "steam_alias", str(target)

        if fetchart_cover(variant, target):
            return game, "fetchart_alias", str(target)

    source = make_card(game, target)

    return game, source, str(target)


def save_all():
    temp = Path("games_with_covers.tmp")

    temp.write_text(
        json.dumps(
            games,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    temp.replace("games_with_covers.json")

    META.write_text(
        json.dumps(metadata, ensure_ascii=False, indent=2),
        encoding="utf-8"
    )

    remaining = [
        {
            "id": game["id"],
            "name": game["name"]
        }
        for game in games
        if not game.get("cover")
    ]

    Path("failed_covers.json").write_text(
        json.dumps(remaining, ensure_ascii=False, indent=2),
        encoding="utf-8"
    )

    fallback = [
        {
            "id": game["id"],
            "name": game["name"],
            "source": game.get("cover_source")
        }
        for game in games
        if game.get("cover_source") in (
            "rawg_card",
            "placeholder"
        )
    ]

    Path("fallback_covers.json").write_text(
        json.dumps(fallback, ensure_ascii=False, indent=2),
        encoding="utf-8"
    )


missing = []

for game in games:
    target = COVERS / f'{game["id"]}.jpg'

    if target.exists() and valid_cover(target):
        game["cover"] = str(target)
        game["cover_source"] = metadata.get(
            str(game["id"]),
            "existing"
        )
    else:
        game.pop("cover", None)
        missing.append(game)

selected = missing[:LIMIT]
total = len(selected)

print("========== FINAL RECOVERY ==========")
print(f"Catalog: {len(games)}")
print(f"Existing: {len(games) - len(missing)}")
print(f"Missing: {len(missing)}")
print(f"Selected: {total}")

start = time.monotonic()
stats = {}

with ThreadPoolExecutor(max_workers=WORKERS) as pool:

    futures = {
        pool.submit(final_recover, game): game
        for game in selected
    }

    for index, future in enumerate(
        as_completed(futures), 1
    ):
        try:
            game, source, path = future.result()

            game["cover"] = path
            game["cover_source"] = source
            metadata[str(game["id"])] = source

        except Exception as error:
            game = futures[future]
            source = "failed"
            print(f"ERROR: {error}", flush=True)

        stats[source] = stats.get(source, 0) + 1

        elapsed = max(time.monotonic() - start, 0.1)
        eta = (total - index) * elapsed / index

        print(
            f"[{index}/{total}] "
            f"{source.upper()}: {game['name']} | "
            f"ETA: {eta / 60:.1f} min",
            flush=True
        )

        if index % 10 == 0:
            save_all()

save_all()

covered = sum(
    1 for game in games if game.get("cover")
)

print("\n========== RESULTS ==========")
print(f"Steam aliases: {stats.get('steam_alias', 0)}")
print(f"Fetchart aliases: {stats.get('fetchart_alias', 0)}")
print(f"RAWG cards: {stats.get('rawg_card', 0)}")
print(f"Placeholders: {stats.get('placeholder', 0)}")
print(f"Failed: {stats.get('failed', 0)}")
print(f"Total covers: {covered}/{len(games)}")
print(f"Still missing: {len(games) - covered}")
print(f"Coverage: {covered / len(games) * 100:.1f}%")
print(f"Time: {(time.monotonic() - start) / 60:.2f} min")
  
