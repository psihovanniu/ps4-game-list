import json
import subprocess
import tempfile
from pathlib import Path
from PIL import Image, ImageOps

LIMIT = 20
COVERS = Path("covers")
COVERS.mkdir(exist_ok=True)

with open("games.json", encoding="utf-8") as f:
    games = json.load(f)

success = 0
failed = 0

for game in games[:LIMIT]:
    name = game["name"]
    game_id = game["id"]
    target = COVERS / f"{game_id}.jpg"

    print(f"Searching: {name}", flush=True)

    try:
        if not target.exists():
            with tempfile.TemporaryDirectory() as tmp:
                subprocess.run(
                    [
                        "fetchart", name, "ps4",
                        "-t", "box", "-y",
                        "-o", tmp
                    ],
                    check=True,
                    timeout=300
                )

                found = False

                for file in Path(tmp).rglob("*"):
                    if not file.is_file():
                        continue

                    try:
                        with Image.open(file) as img:
                            if img.height <= img.width:
                                continue

                            img = ImageOps.pad(
                                img.convert("RGB"),
                                (300, 450),
                                color="black"
                            )

                            img.save(
                                target,
                                "JPEG",
                                quality=85
                            )

                        found = True
                        break

                    except (OSError, ValueError):
                        continue

                if not found:
                    raise RuntimeError("No portrait cover")

        game["cover"] = str(target)
        success += 1
        print(f"OK: {name}", flush=True)

    except Exception as e:
        failed += 1
        print(f"FAILED: {name}: {e}", flush=True)

with open("games_with_covers.json", "w", encoding="utf-8") as f:
    json.dump(games, f, ensure_ascii=False, indent=2)

print(f"Downloaded: {success}")
print(f"Failed: {failed}")
