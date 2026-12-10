
import os
import json
import time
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

    url = f"{BASE_URL}/{endpoint}"

    response = session.get(
        url,
        params=params,
        timeout=30
    )

    if not response.ok:
        print("Ошибка RAWG:", response.status_code)
        print("Ответ:", response.text[:1000])
        response.raise_for_status()

    return response.json()


def main():
    games = []
    seen = set()

    print("Получаем популярные игры PS4...")

    for page in range(1, 10):
        data = api_get("games", {
            "platforms": PLATFORM_ID,
            "ordering": "-rating",
            "page_size": PAGE_SIZE,
            "page": page
        })

        results = data.get("results", [])

        if not results:
            break

        for item in results:
            game_id = item.get("id")

            if not game_id or game_id in seen:
                continue

            seen.add(game_id)

            print("Получаем описание:", item.get("name"))

            details = api_get(f"games/{game_id}")

            games.append({
                "id": game_id,
                "name": item.get("name", ""),
                "year": (item.get("released") or "")[:4],
                "genres": [
                    genre.get("name", "")
                    for genre in details.get("genres", [])
                ],
                "description": details.get("description_raw", ""),
                "background_image": item.get("background_image", ""),
                "rating": item.get("rating", 0)
            })

            time.sleep(0.25)

            if len(games) >= GAMES_LIMIT:
                break

        if len(games) >= GAMES_LIMIT:
            break

    with open("games.json", "w", encoding="utf-8") as file:
        json.dump(
            games,
            file,
            ensure_ascii=False,
            indent=2
        )

    print(f"Успешно сохранено игр: {len(games)}")


if __name__ == "__main__":
    main()
