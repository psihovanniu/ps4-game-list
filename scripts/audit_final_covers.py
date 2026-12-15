import json
from pathlib import Path
from PIL import Image, ImageOps, ImageDraw

CATALOG = Path("games_final.json")
REPORT = Path("cover_validation.json")
COVERS = Path("covers_v1")
OUTPUT = Path("final_cover_audit")

BATCH_SIZE = 24


def load_json(path):
    return json.loads(
        path.read_text(encoding="utf-8")
    )


def main():

    OUTPUT.mkdir(
        parents=True,
        exist_ok=True
    )

    games = load_json(CATALOG)
    report = load_json(REPORT)

    by_id = {
        int(g["id"]): g
        for g in games
    }

    pairs = []

    for pair in report["similar"]:

        pairs.append(pair)

    # Preserve the original report.
    # Pair schema is inspected separately
    # before generating contact sheets.

    result = {
        "catalog_games": len(games),
        "original_similar_pairs": len(pairs),
        "pair_schema": (
            list(pairs[0].keys())
            if pairs else []
        ),
        "missing_covers": [
            game_id
            for game_id in by_id
            if not (
                COVERS / f"{game_id}.jpg"
            ).is_file()
        ]
    }

    (OUTPUT / "audit_summary.json").write_text(
        json.dumps(
            result,
            ensure_ascii=False,
            indent=2
        ),
        encoding="utf-8"
    )

    print(json.dumps(
        result,
        ensure_ascii=False,
        indent=2
    ))

    if result["missing_covers"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
