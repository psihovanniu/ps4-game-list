import json
import hashlib
import shutil
import io
import re
import unicodedata
import requests

from pathlib import Path
from collections import defaultdict
from PIL import Image, ImageOps, ImageDraw, ImageFont

COVERS = Path("covers")
BACKUP = Path("cover_backup")
BACKUP.mkdir(exist_ok=True)

FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

session = requests.Session()


def normalize(name):
    name = unicodedata.normalize("NFKC", name)
    return re.sub(r"[\W_]+", "", name.casefold())


def fingerprint(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def steam_cover(game, target, used):

    name = game["name"]

    try:
        response = session.get(
            "https://store.steampowered.com/api/storesearch/",
            params={
                "term": name,
                "l": "english",
                "cc": "us"
            },
            timeout=15
        )

        response.raise_for_status()

        matches = [
            item
            for item in response.json().get("items", [])
            if normalize(item["name"]) == normalize(name)
        ]

        if len(matches) != 1:
            return False

        appid = matches[0]["id"]

        details = session.get(
            "https://store.steampowered.com/api/appdetails",
            params={"appids": appid},
            timeout=15
        )

        details.raise_for_status()

        result = details.json().get(str(appid), {})

        if not result.get("success"):
            return False

        data = result.get("data", {})

        release = data.get(
            "release_date", {}
        ).get("date", "")

        year = str(game.get("year") or "")

        if not year or year not in release:
            return False

        url = (
            "https://shared.fastly.steamstatic.com/"
            f"store_item_assets/steam/apps/{appid}/"
            "library_600x900.jpg"
        )

        response = session.get(url, timeout=15)
        response.raise_for_status()

        with Image.open(io.BytesIO(response.content)) as source:

            if source.width < 150 or source.height < 150:
                return False

            if source.width >= source.height:
                return False

            image = ImageOps.pad(
                source.convert("RGB"),
                (300, 450),
                color="black"
            )

            image.save(target, format="JPEG", quality=88)

        if fingerprint(target) in used:
            target.unlink()
            return False

        return True

    except Exception:
        return False


def fallback_cover(game, target):

    game_id = game["id"]
    name = game["name"]

    card = Image.new(
        "RGB",
        (300, 450),
        (20, 17, 30)
    )

    background = Path("images") / f"{game_id}.jpg"

    if background.exists():
        try:
            with Image.open(background) as source:

                artwork = ImageOps.fit(
                    source.convert("RGB"),
                    (300, 270)
                )

                card.paste(artwork, (0, 0))

        except Exception:
            pass

    draw = ImageDraw.Draw(card)

    draw.rectangle(
        (0, 270, 300, 450),
        fill=(20, 17, 30)
    )

    draw.rectangle(
        (18, 280, 282, 283),
        fill=(139, 92, 246)
    )

    for size in range(25, 9, -1):

        font = ImageFont.truetype(FONT, size)

        lines = []
        current = ""

        for char in name:

            candidate = current + char

            if draw.textlength(candidate, font=font) > 264:

                lines.append(current.strip())
                current = char

            else:
                current = candidate

        if current:
            lines.append(current.strip())

        if len(lines) * (size + 5) <= 115:
            break

    y = 295

    for line in lines:

        if y + size > 412:
            break

        draw.text(
            (150, y),
            line,
            font=font,
            fill="white",
            anchor="mt"
        )

        y += size + 5

    draw.text(
        (150, 425),
        f"{game.get('year') or ''} | PS4 LIBRARY | {game_id}",
        font=ImageFont.truetype(FONT, 11),
        fill=(167, 139, 250),
        anchor="mm"
    )

    card.save(
        target,
        format="JPEG",
        quality=88
    )


def main():

    with open("games.json", encoding="utf-8") as file:
        games = json.load(file)

    if isinstance(games, dict):
        games = games["games"]

    groups = defaultdict(list)

    for game in games:

        path = COVERS / f'{game["id"]}.jpg'

        if path.is_file():
            groups[fingerprint(path)].append(game)

    duplicates = [
        group
        for group in groups.values()
        if len({g["id"] for g in group}) > 1
    ]

    used = set(groups.keys())

    targets = {
        game["id"]: game
        for group in duplicates
        for game in group
    }

    print("========== COVER REPAIR ==========")
    print(f"Duplicate groups: {len(duplicates)}")
    print(f"Games to repair: {len(targets)}")

    report = []

    for index, game in enumerate(targets.values(), 1):

        game_id = game["id"]

        target = COVERS / f"{game_id}.jpg"
        backup = BACKUP / target.name
        temp = COVERS / f"{game_id}.repair.tmp"

        if not backup.exists():
            shutil.copy2(target, backup)

        if steam_cover(game, temp, used):

            source = "steam_exact"

        else:

            fallback_cover(game, temp)
            source = "rawg_card"

        with Image.open(temp) as image:
            image.verify()

        new_hash = fingerprint(temp)

        if new_hash in used:

            temp.unlink()

            print(f"SKIPPED: {game['name']}")
            continue

        temp.replace(target)
        used.add(new_hash)

        report.append({
            "id": game_id,
            "name": game["name"],
            "source": source
        })

        print(
            f"[{index}/{len(targets)}] "
            f"{source}: {game['name']}",
            flush=True
        )

    Path("cover_repair_report.json").write_text(
        json.dumps(
            report,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    print("========== COMPLETE ==========")
    print(f"Repaired: {len(report)}")
    print(f"Backups: {BACKUP}")
    print("Game catalog unchanged.")


if __name__ == "__main__":
    main()
      
