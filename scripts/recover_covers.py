
import os
import re
import io
import json
import time
import requests
import tempfile
import subprocess
import unicodedata

from pathlib import Path
from PIL import Image, ImageOps
from concurrent.futures import ThreadPoolExecutor, as_completed

WORKERS = 6
LIMIT = int(os.getenv("RECOVER_LIMIT", "300"))

COVERS = Path("covers")
COVERS.mkdir(exist_ok=True)

with open("games.json", encoding="utf-8") as f:
    games = json.load(f)

ALIASES = {
    "PlayerUnknown’s Battlegrounds": [
        "PUBG: BATTLEGROUNDS"
    ],
    "Black Desert Online": [
        "Black Desert"
    ],
    "Observеr": [
        "Observer"
    ],
    "Rust": [
        "Rust Console Edition"
    ],
    "Fortnite Battle Royale": [
        "Fortnite"
    ],
    "Cuisine Royale": [
        "CRSED: F.O.A.D."
    ],
    "Realm Royale": [
        "Realm Royale Reforged"
    ]
}

failed = []


def normalize(name):
    name = unicodedata.normalize("NFKC", name)
    name = name.replace("е", "e")
    return re.sub(r"[\W_]+", "", name.casefold())


def valid_cover(path):
    try:
        with Image.open(path) as img:
            img.verify()
        return True
    except Exception:
        return False


def save_image(img, target):
    if img.width < 150 or img.height < 150:
        return False

    if img.width > img.height * 1.15:
        return False

    img = ImageOps.pad(
        img.convert("RGB"),
        (300, 450),
        color="black"
    )

    temp = target.with_suffix(".tmp")
    img.save(temp, format="JPEG", quality=85)
    temp.replace(target)

    return True


def steam_cover(name, target):
    try:
        response = requests.get(
            "https://store.steampowered.com/api/storesearch/",
            params={
                "term": name,
                "l": "english",
                "cc": "us"
            },
            timeout=(5, 12)
        )

        response.raise_for_status()

        for item in response.json().get("items", []):

            if normalize(item["name"]) != normalize(name):
                continue

            appid = item["id"]

            urls = [
                f"https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/{appid}/library_600x900.jpg",
                f"https://cdn.cloudflare.steamstatic.com/steam/apps/{appid}/library_600x900.jpg"
            ]

            for url in urls:
                try:
                    r = requests.get(
                        url,
                        timeout=(5, 12)
                    )

                    if r.status_code != 200:
                        continue

                    with Image.open(io.BytesIO(r.content)) as img:
                        if save_image(img, target):
                            return True

                except Exception:
                    continue

    except Exception:
        pass

    return False


def fetchart_cover(name, target):
    try:
        with tempfile.TemporaryDirectory() as tmp:

            subprocess.run(
                [
                    "fetchart", name, "ps4",
                    "-t", "box", "-y",
                    "-o", tmp
                ],
                timeout=35,
                check=True,
                stdin=subprocess.DEVNULL,
                capture_output=True
            )

            for file in Path(tmp).rglob("*"):
                if not file.is_file():
                    continue

                try:
                    with Image.open(file) as img:
                        if save_image(img, target):
                            return True
                except Exception:
                    continue

    except Exception:
        pass

    return False


def recover(game):
    name = game["name"]
    target = COVERS / f'{game["id"]}.jpg'

    if target.exists() and valid_cover(target):
        return game, "CACHED", str(target)

    names = [name]

    clean = name.replace("’", "'").replace("е", "e")

    if clean != name:
        names.append(clean)

    names.extend(ALIASES.get(name, []))
    names = list(dict.fromkeys(names))

    for variant in names:
        if fetchart_cover(variant, target):
            return game, "FETCHART", str(target)

    for variant in names:
        if steam_cover(variant, target):
            return game, "STEAM", str(target)

    return game, "FAILED", None


def save_progress():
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

    remaining = [
        {
            "id": game["id"],
            "name": game["name"]
        }
        for game in games
        if not game.get("cover")
    ]

    Path("failed_covers.json").write_text(
        json.dumps(
            remaining,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )


missing = []

for game in games:
    target = COVERS / f'{game["id"]}.jpg'

    if target.exists() and valid_cover(target):
        game["cover"] = str(target)
    else:
        game.pop("cover", None)
        missing.append(game)

selected = missing[:LIMIT]
total = len(selected)

print(f"Catalog: {len(games)}")
print(f"Existing covers: {len(games) - len(missing)}")
print(f"Missing covers: {len(missing)}")
print(f"Selected: {total}")
print(f"Workers: {WORKERS}")

start = time.monotonic()

recovered = 0
steam_count = 0
fetchart_count = 0

with ThreadPoolExecutor(max_workers=WORKERS) as pool:

    futures = [
        pool.submit(recover, game)
        for game in selected
    ]

    for index, future in enumerate(
        as_completed(futures), 1
    ):
        game, source, path = future.result()

        if path:
            game["cover"] = path
            game["cover_source"] = source.lower()
            recovered += 1

            if source == "STEAM":
                steam_count += 1

            if source == "FETCHART":
                fetchart_count += 1

        else:
            failed.append(game["name"])

        elapsed = max(time.monotonic() - start, 0.1)
        eta = (total - index) * elapsed / index

        print(
            f"[{index}/{total}] "
            f"{source}: {game['name']} | "
            f"ETA: {eta / 60:.1f} min",
            flush=True
        )

        if index % 10 == 0:
            save_progress()

save_progress()

covered = sum(
    1 for game in games if game.get("cover")
)

print("\n========== RESULTS ==========")
print(f"Recovered: {recovered}")
print(f"Steam: {steam_count}")
print(f"Fetchart: {fetchart_count}")
print(f"Failed this run: {len(failed)}")
print(f"Total covers: {covered}/{len(games)}")
print(f"Still missing: {len(games) - covered}")
print(f"Coverage: {covered / len(games) * 100:.1f}%")
print(f"Time: {(time.monotonic() - start) / 60:.2f} min")

