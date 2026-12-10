
import os
import json
import time
import re
import requests

from io import BytesIO
from PIL import Image, ImageOps
from deep_translator import GoogleTranslator

API_KEY = os.environ["RAWG_KEY"]
BASE_URL = "https://api.rawg.io/api"

PLATFORM_ID = 18
GAMES_LIMIT = 100
PAGE_SIZE = 40

session = requests.Session()
translator = GoogleTranslator(source="en", target="ru")

GENRES = {
    "Action": "Экшен",
    "Adventure": "Приключения",
    "RPG": "Ролевые",
    "Shooter": "Шутер",
    "Indie": "Инди",
    "Platformer": "Платформер",
    "Puzzle": "Головоломка",
    "Racing": "Гонки",
    "Sports": "Спорт",
    "Simulation": "Симулятор",
    "Strategy": "Стратегия",
    "Fighting": "Файтинг",
    "Arcade": "Аркада",
    "Casual": "Казуальные",
    "Family": "Семейные",
    "Massively Multiplayer": "ММО",
    "Board Games": "Настольные",
    "Card": "Карточные",
    "Educational": "Обучающие"
}

os.makedirs("images", exist_ok=True)


def api_get(endpoint, params=None):
    params = dict(params or {})
    params["key"] = API_KEY

    for attempt in range(3):
        try:
            response = session.get(
                f"{BASE_URL}/{endpoint}",
                params=params,
                timeout=30
            )

            if response.status_code == 404:
                return None

            if response.status_code in (401, 403):
                raise SystemExit("RAWG access denied")

            if response.ok:
                return response.json()

            print("HTTP error:", response.status_code)

        except requests.RequestException:
            print("Connection error")

        time.sleep(5 * (attempt + 1))

    raise RuntimeError("RAWG request failed")


def short_description(text):
    text = re.sub(
        r"#{1,6}\s*[^\n]*\n", " ", text or ""
    )
    text = re.sub(r"<[^>]+>", "", text)
    text = re.sub(r"#{1,6}", "", text)
    text = re.sub(r"\s+", " ", text).strip()

    sentences = re.split(r"(?<=[.!?])\s+", text)

    return " ".join(sentences[:3])[:1500]


def translate(text):
    if not text:
        return "Описание отсутствует.", True

    for attempt in range(3):
        try:
            result = translator.translate(text)

            if result:
                return result, True

        except Exception:
            print("Translation error")
            time.sleep(3 * (attempt + 1))

    return text, False


def download_image(game_id, url):
    if not url:
        return ""

    path = f"images/{game_id}.jpg"

    if os.path.exists(path):
        return path

    try:
        response = session.get(url, timeout=30)
        response.raise_for_status()

        image = Image.open(BytesIO(response.content))
        image = image.convert("RGB")

        image = ImageOps.fit(
            image,
            (640, 360),
            method=Image.Resampling.LANCZOS
        )

        image.save(
            path + ".tmp",
            format="JPEG",
            quality=85,
            optimize=True
        )

        os.replace(path + ".tmp", path)

        return path

    except Exception:
        print("Image download failed:", game_id)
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


def prepare_game(game):
    game["genres"] = [
        GENRES.get(genre, genre)
        for genre in game.get("genres", [])
    ]

    if game.get("description_language") != "ru":
        original = game.get(
            "description_original",
            game.get("description", "")
        )

        game["description_original"] = original

        description, success = translate(original)

        game["description"] = description
        game["description_language"] = (
            "ru" if success else "en"
        )

    game["image"] = download_image(
        game["id"],
        game.get("background_image", "")
    )

    return game


def main():
    games = []

    if os.path.exists("games.json"):
        with open(
            "games.json", encoding="utf-8"
        ) as file:
            games = json.load(file)

    for game in games:
        prepare_game(game)
        save_games(games)

    seen = {game["id"] for game in games}
    page = 1

    while len(games) < GAMES_LIMIT:
        data = api_get("games", {
            "platforms": PLATFORM_ID,
            "ordering": "-added",
            "page_size": PAGE_SIZE,
            "page": page
        })

        if not data:
            break

        results = data.get("results", [])

        if not results:
            break

        for item in results:
            game_id = item.get("id")

            if not game_id or game_id in seen:
                continue

            print("Processing:", item.get("name"))

            details = api_get(
                f"games/{game_id}"
            ) or {}

            genres = (
                details.get("genres")
                or item.get("genres")
                or []
            )

            game = {
                "id": game_id,
                "name": item.get("name", ""),
                "year": (
                    item.get("released") or ""
                )[:4],
                "genres": [
                    genre.get("name", "")
                    for genre in genres
                ],
                "description": short_description(
                    details.get("description_raw", "")
                ),
                "background_image": (
                    item.get("background_image") or ""
                ),
                "rating": item.get("rating", 0)
            }

            games.append(prepare_game(game))
            seen.add(game_id)

            save_games(games)

            print(
                f"Progress: {len(games)}/{GAMES_LIMIT}"
            )

            time.sleep(0.5)

            if len(games) >= GAMES_LIMIT:
                break

        if not data.get("next"):
            break

        page += 1

    save_games(games)

    translated = sum(
        g.get("description_language") == "ru"
        for g in games
    )

    images = sum(
        bool(g.get("image")) for g in games
    )

    print("============================")
    print("Total games:", len(games))
    print("Russian descriptions:", translated)
    print("Downloaded images:", images)
    print("============================")


if __name__ == "__main__":
    main()
        
