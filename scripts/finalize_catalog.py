import json
from pathlib import Path
from datetime import date
from collections import Counter

VERIFIED = Path("games_rechecked.json")
PENDING = Path("games_pending_review.json")
OVERRIDES = Path("scripts/catalog_overrides.json")

OUTPUT = Path("games_final.json")
REVIEW = Path("games_final_review.json")
EXCLUDED = Path("games_excluded.json")
REPORT = Path("catalog_final_report.json")

ALLOWED_FIELDS = {
    "name",
    "year",
    "rating",
    "genres",
    "tags",
    "is_horror",
    "horror_category",
    "description",
    "description_original",
    "ps4_release_date"
}


def load_json(path):
    return json.loads(
        path.read_text(encoding="utf-8")
    )


def save_json(path, data):
    temp = path.with_suffix(".tmp")

    temp.write_text(
        json.dumps(
            data,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    temp.replace(path)


def valid_release(value):
    try:
        released = date.fromisoformat(value)

        return (
            date(2013, 11, 15)
            <= released
            <= date.today()
        )

    except (ValueError, TypeError):
        return False


def apply_override(game, override):

    action = override.get("action")

    if action not in {
        "include",
        "exclude",
        "review"
    }:
        raise ValueError("Invalid override action")

    source = override.get("source", "").strip()
    reason = override.get("reason", "").strip()

    if not source or not reason:
        raise ValueError(
            "Override requires source and reason"
        )

    updated = dict(game)

    fields = override.get("fields", {})

    for key, value in fields.items():

        if key not in ALLOWED_FIELDS:
            raise ValueError(
                f"Forbidden override field: {key}"
            )

        updated[key] = value

    if action == "include":

        if not valid_release(
            updated.get("ps4_release_date")
        ):
            raise ValueError(
                "Invalid confirmed PS4 release date"
            )

        updated["year"] = str(
            date.fromisoformat(
                updated["ps4_release_date"]
            ).year
        )

        updated["ps4_verified"] = True

    updated["verification_source"] = source
    updated["verification_reason"] = reason

    return action, updated


def classify(game, verified):

    tags = {
        str(tag).strip().lower()
        for tag in game.get("tags", [])
    }

    if tags.intersection({
        "dlc",
        "downloadable-content",
        "expansion-pack",
        "add-on"
    }):
        return "review", "Possible DLC"

    if not verified:
        return "review", "Release needs confirmation"

    if not game.get("ps4_verified"):
        return "review", "PS4 verification missing"

    if not valid_release(
        game.get("ps4_release_date")
    ):
        return "review", "Invalid PS4 release date"

    return "include", "Passed RAWG validation"


def main():

    verified = load_json(VERIFIED)
    pending = load_json(PENDING)
    config = load_json(OVERRIDES)

    if config.get("version") != 1:
        raise RuntimeError(
            "Unsupported overrides version"
        )

    overrides = config.get("overrides", {})

    all_games = verified + pending

    ids = [
        int(game["id"])
        for game in all_games
    ]

    if len(ids) != len(set(ids)):
        raise RuntimeError(
            "Duplicate game IDs"
        )

    unknown = set(overrides) - {
        str(game_id)
        for game_id in ids
    }

    if unknown:
        raise RuntimeError(
            f"Unknown override IDs: {unknown}"
        )

    verified_ids = {
        int(game["id"])
        for game in verified
    }

    included = []
    review = []
    excluded = []

    reasons = Counter()

    applied = 0

    for original in all_games:

        game = dict(original)
        game_id = int(game["id"])

        override = overrides.get(str(game_id))

        if override is not None:

            action, game = apply_override(
                game,
                override
            )

            reason = override["reason"]
            applied += 1

        else:

            action, reason = classify(
                game,
                game_id in verified_ids
            )

        if int(game["id"]) != game_id:
            raise RuntimeError(
                "Game ID was modified"
            )

        if action == "include":

            included.append(game)

        elif action == "exclude":

            excluded.append({
                "game": game,
                "reason": reason
            })

        else:

            review.append({
                "game": game,
                "reason": reason
            })

        reasons[reason] += 1

    included.sort(
        key=lambda game: (
            game.get("name", "").casefold(),
            int(game["id"])
        )
    )

    if len(included) < 2000:
        raise RuntimeError(
            "Catalog unexpectedly small"
        )

    if (
        len(included)
        + len(review)
        + len(excluded)
        != len(all_games)
    ):
        raise RuntimeError(
            "Catalog records lost"
        )

    save_json(OUTPUT, included)
    save_json(REVIEW, review)
    save_json(EXCLUDED, excluded)

    report = {
        "original": len(all_games),
        "included": len(included),
        "pending_review": len(review),
        "excluded": len(excluded),
        "applied_overrides": applied,
        "reasons": dict(reasons)
    }

    save_json(REPORT, report)

    print("========== FINAL CATALOG ==========")

    for key, value in report.items():
        print(f"{key}: {value}")

    print("Original records preserved")
    print("Game IDs preserved")


if __name__ == "__main__":
    main()
