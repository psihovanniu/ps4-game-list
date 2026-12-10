
import os
import json
import time
import re
import requests

API_KEY = os.environ["RAWG_KEY"]
BASE_URL = "https://api.rawg.io/api"

PLATFORM_ID = 18
GAMES_LIMIT = 100
PAGE_SIZE = 40

session = requests.Session()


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

            if response.status_code in (401, 403, 429):
                raise SystemExit(
                    f"RAWG error: {response.status_code}"
                )

            if response.ok:
                return response.json()

            print("HTTP error:", response.status_code)

        except requests.RequestException:
            print("Connection error")

        time.sleep(3 * (attempt + 1))

    raise RuntimeError("RAWG request failed")


def short_description(description):
    description = re.sub(
        r"\s+", " ", description or ""
    ).strip()

    sentences = re.split(
        r"(?<=[.!?])\s+", description
    )

    return " ".join(sentences[:3])


def save_games(games):
    with open(
        "games.json.tmp", "w", encoding="utf-8"
    ) as file:
        json.dump(
            games,
            file,
            ensure_ascii=False,
            indent=2
        )

    os.replace("games.json.tmp", "games.json")


def main():
    games = []

    if os.path.exists("games.json"):
        with open(
            "games.json", encoding="utf-8"
        ) as file:
            games = json.load(file)

    seen = {game["id"] for game in games}
    page = 1

    print("Loading PS4 games...")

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

            name = item.get("name", "")
            print("Processing:", name)

            details = api_get(
                f"games/{game_id}"
            ) or {}

            genres = (
                details.get("genres")
                or item.get("genres")
                or []
            )

            games.append({
                "id": game_id,
                "name": name,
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
            })

            seen.add(game_id)
            save_games(games)

            print(
                f"Progress: {len(games)}/{GAMES_LIMIT}"
            )

            time.sleep(0.25)

            if len(games) >= GAMES_LIMIT:
                break

        if not data.get("next"):
            break

        page += 1

    save_games(games)

    print("-------------------------")
    print("Catalog completed!")
    print("Total games:", len(games))
    print("-------------------------")


if __name__ == "__main__":
    main()
    
