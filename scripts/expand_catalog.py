import os
import json
import time
import threading

from pathlib import Path
from concurrent.futures import (
    ThreadPoolExecutor,
    as_completed
)

import fetch_games as loader

TARGET = int(
    os.getenv("CATALOG_TARGET", "7000")
)

WORKERS = 16

loader.api_slots = threading.Semaphore(8)
loader.translation_slots = threading.Semaphore(8)

CATALOG = Path("games.json")

BACKUP = Path(
    "games_before_expansion.json"
)

REPORT = Path("expansion_report.json")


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


def main():

    start = time.monotonic()

    original = CATALOG.read_text(
        encoding="utf-8"
    )

    data = json.loads(original)

    games = (
        data["games"]
        if isinstance(data, dict)
        else data
    )

    existing = {
        int(game["id"]): game
        for game in games
    }

    assert len(existing) == len(games)

    original_ids = set(existing)

    if not BACKUP.exists():

        BACKUP.write_text(
            original,
            encoding="utf-8"
        )

    print("========== PS4 LIBRARY 1.0 ==========")
    print("Existing:", len(existing))
    print("Target:", TARGET)
    print("Workers:", WORKERS)

    required = max(
        0, TARGET - len(existing)
    )

    candidates = {}

    page = 1

    while len(candidates) < required:

        response = loader.api_get(
            "games",
            {
                "platforms": loader.PLATFORM_ID,
                "ordering": "-added",
                "page_size": loader.PAGE_SIZE,
                "page": page
            }
        )

        if not response:
            break

        for item in response.get(
            "results", []
        ):

            game_id = int(
                item.get("id") or 0
            )

            if game_id <= 0:
                continue

            if game_id in existing:
                continue

            if not item.get("name"):
                continue

            candidates[game_id] = item

            if len(candidates) >= required:
                break

        print(
            f"Page {page}: "
            f"{len(candidates)}/{required}",
            flush=True
        )

        if not response.get("next"):
            break

        page += 1

    failed = []

    def checkpoint():

        assert original_ids.issubset(existing)

        result = list(existing.values())

        save_json(CATALOG, result)

        save_json(
            REPORT,
            {
                "target": TARGET,
                "original": len(original_ids),
                "added": len(
                    set(existing) - original_ids
                ),
                "total": len(result),
                "failed": failed
            }
        )

    with ThreadPoolExecutor(
        max_workers=WORKERS
    ) as executor:

        futures = {

            executor.submit(
                loader.process_game,
                item,
                None
            ): game_id

            for game_id, item
            in candidates.items()
        }

        for index, future in enumerate(
            as_completed(futures), 1
        ):

            game_id = futures[future]

            try:

                game = future.result()

                assert int(game["id"]) == game_id

                existing[game_id] = game

                print(
                    f"[{index}/{len(candidates)}] "
                    f"OK: {game['name']}",
                    flush=True
                )

            except Exception as error:

                failed.append(game_id)

                print(
                    f"FAILED: {game_id} "
                    f"{type(error).__name__}",
                    flush=True
                )

            if index % 100 == 0:

                checkpoint()

                elapsed = max(
                    1,
                    time.monotonic() - start
                )

                print(
                    f"Saved: {len(existing)} games | "
                    f"Time: {elapsed / 60:.1f} min",
                    flush=True
                )

    checkpoint()

    baseline = json.loads(
        BACKUP.read_text(encoding="utf-8")
    )

    if isinstance(baseline, dict):
        baseline = baseline["games"]

    baseline_ids = {
        int(game["id"])
        for game in baseline
    }

    assert baseline_ids.issubset(existing)

    new_ids = sorted(
        set(existing) - baseline_ids
    )

    save_json(
        Path("new_game_ids.json"),
        new_ids
    )

    print("========== RESULTS ==========")
    print("Total:", len(existing))
    print("New games:", len(new_ids))
    print("Failed:", len(failed))
    print("Original IDs preserved")
    print("Original covers untouched")
    print(
        "Minutes:",
        round(
            (time.monotonic() - start) / 60,
            1
        )
    )

    if failed or len(existing) < TARGET:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
  
