
import json
import os
import subprocess
import tempfile
import time

from pathlib import Path
from PIL import Image, ImageOps
from concurrent.futures import ThreadPoolExecutor, as_completed

LIMIT = int(os.getenv("COVERS_LIMIT", "2000"))
WORKERS = 6
RETRIES = 2
TIMEOUT = 45

COVERS = Path("covers")
COVERS.mkdir(exist_ok=True)

with open("games.json", encoding="utf-8") as f:
    games = json.load(f)

failed_games = []


def save_progress():
    temp = Path("games_with_covers.tmp")

    temp.write_text(
        json.dumps(games, ensure_ascii=False, indent=2),
        encoding="utf-8"
    )

    temp.replace("games_with_covers.json")

    Path("failed_covers.json").write_text(
        json.dumps(failed_games, ensure_ascii=False, indent=2),
        encoding="utf-8"
    )


def valid_cover(path):
    try:
        with Image.open(path) as img:
            if img.size != (300, 450):
                return False
            img.verify()
        return True
    except Exception:
        return False


def download_cover(game):
    name = game["name"]
    target = COVERS / f'{game["id"]}.jpg'

    if target.exists():
        if valid_cover(target):
            return game, str(target), "CACHED", ""

        target.unlink(missing_ok=True)

    error = ""

    for attempt in range(RETRIES):
        try:
            with tempfile.TemporaryDirectory() as tmp:

                subprocess.run(
                    [
                        "fetchart",
                        name,
                        "ps4",
                        "-t", "box",
                        "-y",
                        "-o", tmp
                    ],
                    check=True,
                    timeout=TIMEOUT,
                    stdin=subprocess.DEVNULL,
                    capture_output=True,
                    text=True
                )

                for file in Path(tmp).rglob("*"):
                    if not file.is_file():
                        continue

                    try:
                        with Image.open(file) as img:

                            if img.height <= img.width:
                                continue

                            cover = ImageOps.pad(
                                img.convert("RGB"),
                                (300, 450),
                                color="black"
                            )

                            temp_target = target.with_suffix(".tmp")

                            cover.save(
                                temp_target,
                                format="JPEG",
                                quality=85
                            )

                            temp_target.replace(target)

                        return game, str(target), "OK", ""

                    except (OSError, ValueError):
                        continue

                error = "No portrait cover found"

        except subprocess.TimeoutExpired:
            error = "Timeout"

        except subprocess.CalledProcessError as e:
            error = (e.stderr or str(e))[-500:]

        except Exception as e:
            error = str(e)

        if attempt + 1 < RETRIES:
            time.sleep(2)

    return game, None, "FAILED", error


start = time.monotonic()

success = 0
downloaded = 0
failed = 0
cached = 0

selected = games[:LIMIT]
total = len(selected)

# Restore cover paths for all cached games.
for game in games:
    target = COVERS / f'{game["id"]}.jpg'

    if target.exists() and valid_cover(target):
        game["cover"] = str(target)
    else:
        game.pop("cover", None)

print("========== PS4 LIBRARY ==========")
print(f"Catalog: {len(games)}")
print(f"Selected: {total}")
print(f"Workers: {WORKERS}")
print("=================================")

with ThreadPoolExecutor(max_workers=WORKERS) as pool:

    futures = [
        pool.submit(download_cover, game)
        for game in selected
    ]

    for index, future in enumerate(
        as_completed(futures), 1
    ):
        game, path, status, error = future.result()

        if path:
            game["cover"] = path
            success += 1

            if status == "CACHED":
                cached += 1
            else:
                downloaded += 1

        else:
            failed += 1

            failed_games.append({
                "id": game["id"],
                "name": game["name"],
                "error": error
            })

        elapsed = max(time.monotonic() - start, 0.1)
        speed = index / elapsed
        remaining = (total - index) / speed
        percent = index / total * 100

        print(
            f"[{index}/{total}] "
            f"{percent:.1f}% | "
            f"{status}: {game['name']} | "
            f"ETA: {remaining / 60:.1f} min",
            flush=True
        )

        if index % 20 == 0:
            save_progress()

save_progress()

elapsed = time.monotonic() - start

print("\n========== RESULTS ==========")
print(f"Total: {total}")
print(f"Success: {success}")
print(f"Downloaded: {downloaded}")
print(f"Cached: {cached}")
print(f"Failed: {failed}")
print(f"Time: {elapsed / 60:.2f} minutes")

if total:
    print(f"Success rate: {success / total * 100:.1f}%")

print("=============================")
