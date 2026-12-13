import json
import re
from pathlib import Path
from collections import Counter

CATALOG = Path("games.json")

HORROR_SERIES = (
    "resident evil",
    "silent hill",
    "fatal frame",
    "project zero",
    "outlast",
    "amnesia",
    "the evil within",
    "dead space",
    "alien isolation",
    "layers of fear",
    "visage",
    "madison",
    "soma",
    "little nightmares",
    "the dark pictures",
    "until dawn",
    "the quarry",
    "tormented souls",
    "remothered",
    "five nights at freddy",
    "observer",
    "song of horror",
    "darkwood",
    "blair witch",
    "home sweet home",
    "white day",
    "dreadout"
)

HORROR_ELEMENTS = (
    "call of duty",
    "days gone",
    "the last of us",
    "doom",
    "dying light",
    "dead island",
    "left 4 dead",
    "world war z",
    "bloodborne",
    "dark souls",
    "metro",
    "wolfenstein",
    "bioshock",
    "control"
)

STRONG_TAGS = {
    "survival horror",
    "psychological horror"
}

WEAK_TAGS = {
    "horror",
    "zombies",
    "dark fantasy",
    "gore",
    "supernatural",
    "scary"
}


def normalize(value):

    return re.sub(
        r"\s+",
        " ",
        re.sub(
            r"[^\w\s]",
            " ",
            str(value).casefold()
        )
    ).strip()


def read_names(items):

    result = set()

    for item in items or []:

        if isinstance(item, dict):
            item = item.get("name", "")

        if isinstance(item, str):
            result.add(normalize(item))

    return result


def matches_series(name, series):

    for title in series:

        title = normalize(title)

        if (
            name == title
            or name.startswith(title + " ")
        ):
            return True

    return False


def classify(game):

    name = normalize(
        game.get("name", "")
    )

    tags = read_names(
        game.get("tags", [])
    )

    genres = read_names(
        game.get("genres", [])
    )

    if matches_series(name, HORROR_ELEMENTS):

        return "elements"

    if matches_series(name, HORROR_SERIES):

        return "horror"

    if genres & STRONG_TAGS:

        return "horror"

    if "horror" in genres:

        return "horror"

    if tags & STRONG_TAGS:

        return "horror"

    if tags & WEAK_TAGS:

        return "elements"

    return "none"


def main():

    original = CATALOG.read_text(
        encoding="utf-8"
    )

    data = json.loads(original)

    games = (
        data["games"]
        if isinstance(data, dict)
        else data
    )

    original_ids = [
        game["id"] for game in games
    ]

    counts = Counter()

    changes = []

    for game in games:

        old = bool(
            game.get("is_horror", False)
        )

        category = classify(game)

        game["is_horror"] = (
            category == "horror"
        )

        game["horror_category"] = category

        counts[category] += 1

        if old != game["is_horror"]:

            changes.append({
                "id": game["id"],
                "name": game["name"],
                "old": old,
                "new": game["is_horror"],
                "category": category
            })

    assert original_ids == [
        game["id"] for game in games
    ]

    assert len(original_ids) == len(
        set(original_ids)
    )

    backup = Path(
        "games_before_classification.json"
    )

    if not backup.exists():

        backup.write_text(
            original,
            encoding="utf-8"
        )

    temporary = CATALOG.with_suffix(".tmp")

    temporary.write_text(
        json.dumps(
            data,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    temporary.replace(CATALOG)

    Path("genre_report.json").write_text(
        json.dumps(
            {
                "counts": dict(counts),
                "changes": changes
            },
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    print("========== GENRE REPORT ==========")

    print("Total games:", len(games))
    print("Horror:", counts["horror"])
    print("Horror elements:", counts["elements"])
    print("Other:", counts["none"])
    print("Corrected:", len(changes))

    print("========== READY ==========")


if __name__ == "__main__":
    main()
      
