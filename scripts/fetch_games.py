
import os
import json
import time
import re
import requests
import threading

from io import BytesIO
from PIL import Image, ImageOps
from concurrent.futures import ThreadPoolExecutor, as_completed

API_KEY = os.environ["RAWG_KEY"]
BASE_URL = "https://api.rawg.io/api"

PLATFORM_ID = 18
GAMES_LIMIT = 100
PAGE_SIZE = 40
WORKERS = 6

GENRES = {
    "Action": "Экшен",
    "Adventure": "Приключения",
    "RPG": "Ролевые",
    "Shooter": "Шутер",
    "Indie": "Инди",
    "Platformer": "Платформер",
    "Puzzle": "Головоломки",
    "Racing": "Гонки",
    "Sports": "Спорт",
    "Simulation": "Симуляторы",
    "Strategy": "Стратегии",
    "Fighting": "Файтинги",
    "Arcade": "Аркады",
    "Casual": "Казуальные",
    "Family": "Семейные",
    "Massively Multiplayer": "ММО",
    "Board Games": "Настольные",
    "Card": "Карточные",
    "Educational": "Обучающие",
    "Horror": "Хорроры"
}

os.makedirs("images", exist_ok=True)

local = threading.local()
translation_slots = threading.Semaphore(3)
api_slots = threading.Semaphore(3)


def session():
    if not hasattr(local, "session"):
        local.session = requests.Session()
    return local.session


def log(message):
    print(message, flush=True)


def api_get(endpoint, params=None):
    params = dict(params or {})
    params["key"] = API_KEY

    for attempt in range(3):
        try:
            with api_slots:
                response = session().get(
                    f"{BASE_URL}/{endpoint}",
                    params=params,
                    timeout=(5, 15)
                )

            if response.status_code == 404:
                return None

            if response.status_code in (401, 403):
                raise RuntimeError("RAWG access denied")

            if response.ok:
                return response.json()

            log(f"RAWG HTTP {response.status_code}")

        except requests.RequestException:
            log("RAWG connection error")

        time.sleep(3 * (attempt + 1))

    raise RuntimeError("RAWG request failed")


def clean_description(text):
    text = re.sub(r"<[^>]+>", " ", text or "")
    text = re.sub(
        r"(?m)^\s*#{1,6}\s*[^\n]*",
        " ",
        text
    )
    text = re.sub(r"\s+", " ", text).strip()

    sentences = re.split(r"(?<=[.!?])\s+", text)

    return " ".join(sentences[:3])[:1200]


def translate(text):
    if not text:
        return "Описание отсутствует.", "ru"

    for attempt in range(2):
        try:
            with translation_slots:
                response = session().get(
                    "https://translate.googleapis.com/translate_a/single",
                    params={
                        "client": "gtx",
                        "sl": "en",
                        "tl": "ru",
                        "dt": "t",
                        "q": text
                    },
                    timeout=(5, 12)
                )

            response.raise_for_status()
            data = response.json()

            result = "".join(
                part[0]
                for part in data[0]
                if part and part[0]
            )

            if result.strip():
                return result, "ru"

        except Exception:
            time.sleep(2 * (attempt + 1))

    return text, "en"


def download_image(game_id, url):
    if not url:
        return ""

    path = f"images/{game_id}.jpg"

    if os.path.exists(path):
        try:
            with Image.open(path) as image:
                image.verify()
            return path
        except Exception:
            os.remove(path)

    for attempt in range(2):
        try:
            response = session().get(
                url,
                timeout=(5, 15)
            )

            response.raise_for_status()

            with Image.open(
                BytesIO(response.content)
            ) as source:

                image = ImageOps.fit(
                    source.convert("RGB"),
                    (640, 360),
                    method=Image.Resampling.LANCZOS
                )

                image.save(
                    path + ".tmp",
                    format="JPEG",
                    quality=80,
                    optimize=True
                )

            os.replace(path + ".tmp", path)

            return path

        except Exception:
            time.sleep(2)

    log(f"Image failed: {game_id}")
    return ""


def save_games(games):
    with open(
        "games.json.tmp",
        "w",
        encoding="utf-8"
    ) as file:
        json.dump(
            games,
            file,
            ensure_ascii=False,
            indent=2
        )

    os.replace("games.json.tmp", "games.json")


def load_games():
    if not os.path.exists("games.json"):
        return {}

    with open("games.json", encoding="utf-8") as file:
        games = json.load(file)

    return {
        game["id"]: game
        for game in games
        if game.get("id")
    }


def process_game(item, old):
    game_id = item["id"]
    name = item.get("name", "")

    game = dict(old or {})

    needs_details = (
        not old
        or "tags" not in game
    )

    details = {}

    if needs_details:
        details = api_get(
            f"games/{game_id}"
        ) or {}

    game["id"] = game_id
    game["name"] = name

    game["year"] = (
        item.get("released") or ""
    )[:4] or game.get("year", "")

    game["rating"] = item.get(
        "rating", game.get("rating", 0)
    )

    game["background_image"] = (
        item.get("background_image")
        or game.get("background_image", "")
    )

    if needs_details:
        raw_genres = (
            details.get("genres")
            or item.get("genres")
            or []
        )

        genres = [
            GENRES.get(g["name"], g["name"])
            for g in raw_genres
            if g.get("name")
        ]

        if not genres:
            genres = game.get("genres", [])

        raw_tags = (
            details.get("tags")
            or item.get("tags")
            or []
        )

        tags = [
            tag.get("slug", "").lower()
            for tag in raw_tags
            if tag.get("slug")
        ]

        horror = any(
            "horror" in tag
            for tag in tags
        )

        if horror and "Хорроры" not in genres:
            genres.append("Хорроры")

        game["genres"] = genres
        game["tags"] = tags
        game["is_horror"] = horror

    original = game.get(
        "description_original", ""
    )

    if not original:
        original = clean_description(
            details.get("description_raw", "")
        )

    if not original and not game.get(
        "description_language"
    ):
        original = game.get("description", "")

    game["description_original"] = original

    if (
        game.get("description_language") != "ru"
        or not game.get("description")
    ):
        description, language = translate(original)

        game["description"] = description
        game["description_language"] = language

    game["image"] = download_image(
        game_id,
        game["background_image"]
    )

    return game


def main():
    start = time.monotonic()

    cached = load_games()

    log(f"Cached games: {len(cached)}")
    log(f"Workers: {WORKERS}")
    log(f"Target: {GAMES_LIMIT}")
    log("Loading game list...")

    items = {}
    page = 1

    while len(items) < GAMES_LIMIT:
        data = api_get("games", {
            "platforms": PLATFORM_ID,
            "ordering": "-added",
            "page_size": PAGE_SIZE,
            "page": page
        })

        if not data:
            break

        for item in data.get("results", []):
            if item.get("id"):
                items[item["id"]] = item

            if len(items) >= GAMES_LIMIT:
                break

        log(f"Found: {len(items)}/{GAMES_LIMIT}")

        if not data.get("next"):
            break

        page += 1

    total = len(items)
    completed = 0
    failed = 0

    results = dict(cached)

    with ThreadPoolExecutor(
        max_workers=WORKERS
    ) as executor:

        futures = {
            executor.submit(
                process_game,
                item,
                cached.get(game_id)
            ): game_id

            for game_id, item in items.items()
        }

        for future in as_completed(futures):
            game_id = futures[future]
            completed += 1

            try:
                game = future.result()
                results[game_id] = game

                elapsed = time.monotonic() - start

                log(
                    f"[{completed}/{total}] "
                    f"{game['name']} | "
                    f"Lang: {game['description_language']} | "
                    f"Image: {'OK' if game['image'] else 'NO'} | "
                    f"{elapsed:.0f}s"
                )

            except Exception as error:
                failed += 1

                log(
                    f"[{completed}/{total}] "
                    f"FAILED ID {game_id}: "
                    f"{type(error).__name__}"
                )

            ordered = [
                results[gid]
                for gid in items
                if gid in results
            ]

            ordered.extend(
                game
                for gid, game in results.items()
                if gid not in items
            )

            save_games(ordered)

    games = list(results.values())
    elapsed = time.monotonic() - start

    log("============================")
    log(f"Total games: {len(games)}")
    log(f"Failed: {failed}")

    log(
        "Russian: " + str(sum(
            g.get("description_language") == "ru"
            for g in games
        ))
    )

    log(
        "Images: " + str(sum(
            bool(g.get("image"))
            for g in games
        ))
    )

    log(
        "Horror games: " + str(sum(
            g.get("is_horror", False)
            for g in games
        ))
    )

    log(f"Time: {elapsed / 60:.1f} minutes")
    log("============================")

    if failed or total < GAMES_LIMIT:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
