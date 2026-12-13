from pathlib import Path
import subprocess
import sys
import re


subprocess.run(
    [sys.executable, "scripts/finalize_v06.py"],
    check=True
)


def replace_once(text, old, new):

    if text.count(old) != 1:
        raise RuntimeError(
            f"Expected one match: {old[:100]}"
        )

    return text.replace(old, new, 1)


main_path = Path("src/main.cpp")
profile_path = Path("src/views_profile.hpp")

main = main_path.read_text(encoding="utf-8")
profile = profile_path.read_text(encoding="utf-8")


# Connect achievement storage and notifications.

main = replace_once(
    main,
    '#include "views_profile.hpp"',
    '''#include "achievements.hpp"
#include "notifications.hpp"
#include "views_achievements.hpp"

Achievements::Store achievementStore;
Notifications::State notifications;
AchievementView::State achievementView;

bool achievementsReady = false;
bool achievementStartup = true;

#include "views_profile.hpp"'''
)


# Expand statistics to all 100 achievements.

main = replace_once(
    main,
    "    recommendedGames = Recommendations::recommend(",
    '''    AchievementList::expand(
        playerStats,
        database,
        libraryStore
    );

    if (achievementsReady) {

        std::vector<
            Recommendations::Achievement
        > earned;

        if (achievementStore.synchronize(
            playerStats, earned
        )) {

            if (!achievementStartup) {

                for (const auto& a : earned) {

                    notifications.push(
                        Notifications::Achievement,
                        "Получено достижение!",
                        a.name
                    );
                }
            }

        } else {

            logStep("FAIL achievement save");
        }
    }

    achievementView.rebuild(playerStats);

    recommendedGames = Recommendations::recommend('''
)


# Initialize achievement storage before statistics.

main = replace_once(
    main,
    "    catalogView.init(database);",
    '''    achievementsReady =
        achievementStore.load(
            "/data/gamelist/achievements.json"
        );

    if (!achievementsReady)
        logStep("FAIL achievement load");

    catalogView.init(database);'''
)


# Avoid showing old achievements on startup.

main = replace_once(
    main,
    "    newestGames = Recommendations::newest(",
    '''    achievementStartup = false;

    newestGames = Recommendations::newest('''
)


# Replace the old ten-achievement screen.

profile = replace_once(
    profile,
    "drawAchievements(scene, stats);",
    '''AchievementView::draw(
                    scene,
                    achievementView,
                    stats
                );'''
)


# Achievement navigation.

main = replace_once(
    main,
    "    if (profileView.section == 0) {",
    '''    if (profileView.section == 1) {

        if (input.pressed(Input::B_SQUARE)) {

            achievementView.nextFilter(playerStats);

            return true;
        }

        if (input.repeat(Input::B_LEFT)) {

            achievementView.move(-1);
            changed = true;
        }

        if (input.repeat(Input::B_RIGHT)) {

            achievementView.move(1);
            changed = true;
        }

        if (input.repeat(Input::B_UP)) {

            achievementView.move(-2);
            changed = true;
        }

        if (input.repeat(Input::B_DOWN)) {

            achievementView.move(2);
            changed = true;
        }

        return changed;
    }

    if (profileView.section == 0) {'''
)


# Notify about library save failures.

main = replace_once(
    main,
    '    if (saveFailed)\n        logStep("FAIL library save");',
    '''    if (saveFailed) {

        logStep("FAIL library save");

        notifications.push(
            Notifications::Error,
            "Ошибка сохранения",
            "Не удалось записать библиотеку"
        );
    }'''
)


# Manual backup notification.

pattern = (
    r'profileView\.message\s*=\s*'
    r'libraryStore\.backup\(\)\s*'
    r'\?\s*"Резервная копия создана"\s*'
    r':\s*"Ошибка создания копии";'
)

main, count = re.subn(
    pattern,
    '''{
                    bool ok = libraryStore.backup();

                    profileView.message =
                        ok
                        ? "Резервная копия создана"
                        : "Ошибка создания копии";

                    notifications.push(
                        ok
                            ? Notifications::Success
                            : Notifications::Error,
                        profileView.message,
                        ok
                            ? "Данные успешно сохранены"
                            : "Проверьте доступ к файлам"
                    );
                    }''',
    main
)

assert count == 1, "Backup handler not found"


# Restore notifications.

main = replace_once(
    main,
    '"Сохранение восстановлено";',
    '''"Сохранение восстановлено";

                notifications.push(
                    Notifications::Success,
                    "Прогресс восстановлен",
                    "Библиотека обновлена"
                );'''
)

main = replace_once(
    main,
    '"Ошибка восстановления";',
    '''"Ошибка восстановления";

                notifications.push(
                    Notifications::Error,
                    "Ошибка восстановления",
                    "Не удалось прочитать копию"
                );'''
)


# Draw notifications and clear both framebuffers
# after a notification disappears.

main = replace_once(
    main,
    "        if (changed)\n            dirty = 2;",
    '''        if (notifications.update())
            changed = true;

        if (changed)
            dirty = 2;'''
)

main = replace_once(
    main,
    "            drawInterface(scene);",
    '''            drawInterface(scene);
            notifications.draw(scene);'''
)


# Version label.

main = main.replace(
    'logStep("start v0.6");',
    'logStep("start v0.6.1");'
)


# Verify essential integration points.

assert "scene.SetActiveFrameBuffer(0);" in main
assert "scene.FrameBufferSwap();" in main
assert "AchievementList::expand(" in main
assert "achievementStore.synchronize(" in main
assert "notifications.draw(scene);" in main
assert "AchievementView::draw(" in profile


main_path.write_text(main, encoding="utf-8")
profile_path.write_text(profile, encoding="utf-8")

print("========== V0.6.1 INTEGRATION ==========")
print("OK: 100 achievements")
print("OK: Achievement storage")
print("OK: Achievement navigation")
print("OK: Notifications")
print("OK: Backup feedback")
print("OK: Framebuffer fix preserved")
print("========== READY ==========")
  
