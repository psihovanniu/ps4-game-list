#include "locales.hpp"
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <ctime>
#include <sys/stat.h>
#include <unistd.h>

#include "graphics.h"
#include "controller.h"

#include "renderer.hpp"
#include "text.hpp"
#include "catalog.hpp"
#include "image_cache.hpp"
#include "library.hpp"
#include "input.hpp"
#include "keyboard.hpp"
#include "game_page.hpp"
#include "recommendations.hpp"

#include <orbis/UserService.h>

Catalog::Database database;
Images::Cache imageCache;
Lib::Store libraryStore;

Keyboard::State keyboard;
Input::State input;

Text::Font titleFont;
Text::Font regularFont;
Text::Font smallFont;

int userId = 0;

std::string assetRoot = "/app0/";

const char* LIBRARY_DIR = "/data/gamelist";
const char* LIBRARY_PATH =
    "/data/gamelist/library.json";

Color background = {12, 12, 18};
Color sidebar = {20, 20, 29};
Color card = {30, 30, 43};
Color border = {48, 48, 61};
Color accent = {112, 69, 212};
Color highlight = {167, 139, 250};
Color white = {245, 245, 247};
Color secondary = {185, 185, 201};
Color muted = {153, 153, 170};
Color blue = {113, 154, 255};
Color red = {237, 116, 125};

inline void rectangle(
    Scene2D& scene,
    Renderer::Rectangle r,
    Color color
) {

    int x1 = std::max(0, r.x);
    int y1 = std::max(0, r.y);

    int x2 = std::min(
        1920, r.x + r.width
    );

    int y2 = std::min(
        1080, r.y + r.height
    );

    if (x2 <= x1 || y2 <= y1)
        return;

    scene.DrawRectangle(
        x1,
        y1,
        x2 - x1,
        y2 - y1,
        color
    );
}

Renderer::Layout layout;

#include "runtime_v1.hpp"
#include "error_screen_v1.hpp"

RuntimeV1::State runtime;

static void logStep(const char* message) {

    FILE* file = std::fopen(
        "/data/ps4lib_boot.log",
        "a"
    );

    if (!file)
        return;

    std::fprintf(
        file,
        "[%ld] %s\n",
        static_cast<long>(
            std::time(nullptr)
        ),
        message
    );

    std::fclose(file);
}

static bool loadFonts(Scene2D& scene) {

    if (!titleFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-SemiBold.ttf",
        48
    )) {

        logStep("FAIL title font");

        return false;
    }

    if (!regularFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        32
    )) {

        logStep("FAIL regular font");

        return false;
    }

    if (!smallFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        26
    )) {

        logStep("FAIL small font");

        return false;
    }

    return true;
}

static void refreshProgress(
    bool silent = false
) {

    runtime.stats =
        Recommendations::calculate(
            database,
            libraryStore
        );

    AchievementList::expand(
        runtime.stats,
        database,
        libraryStore
    );

    if (!runtime.app.playerReady || !runtime.achievements.canSave() || !runtime.progression.initialized) {
        logStep("Profile progress read-only");
        runtime.achievements.apply(runtime.stats);
        runtime.app.currentXP = runtime.progression.xp;
        runtime.app.currentLevel = runtime.progression.level();
        return;
    }

    if (!ProgressionV1::update(
        runtime.app,
        runtime.progression,
        libraryStore,
        runtime.achievements,
        runtime.stats,
        runtime.notifications,
        silent
    )) {

        logStep("FAIL progression update");
    }

    runtime.app.currentXP =
        runtime.progression.xp;

    runtime.app.currentLevel =
        runtime.progression.level();
}

static void showErrors() {

    if (runtime.app.error.empty())
        return;

    if (!runtime.app.ready)
        return;

    runtime.notifications.push(
        Notifications::Error,
        Locale::get(Locale::Key::Error),
        runtime.app.error
    );

    logStep(
        runtime.app.error.c_str()
    );

    runtime.app.error.clear();
}

int main() {

    mkdir(LIBRARY_DIR, 0777);

    FILE* file = std::fopen(
        "/data/ps4lib_boot.log",
        "w"
    );

    if (file)
        std::fclose(file);

    logStep("start PS4 Library 1.13");

    Scene2D scene(1920, 1080, 4);

    if (!scene.Init(
        64 * 1024 * 1024,
        2
    )) {

        logStep("FAIL graphics init");

        return 1;
    }

    scene.SetActiveFrameBuffer(0);

    logStep("graphics ok");

    if (!loadFonts(scene))
        return 1;

    logStep("fonts ok");

    if (!InputKeyboardV1::selfTest()) {

        logStep("FAIL keyboard UTF test");

        return ErrorScreenV1::show(
            scene,
            "E001",
            Locale::get(Locale::Key::Keyboard_test_failed)
        );
    }

    logStep("keyboard UTF test ok");

    if (!RestoreV1::recoverInterrupted()) {

        logStep("FAIL restore recovery");

        return ErrorScreenV1::show(
            scene,
            "E002",
            Locale::get(Locale::Key::Recovery_failed)
        );
    }

    assetRoot = "/app0/";

    if (!database.load(
        "/app0/games.json"
    )) {

        logStep("FAIL catalog load");

        return ErrorScreenV1::show(
            scene,
            "E003",
            Locale::get(Locale::Key::Catalog_unavailable)
        );
    }

    logStep("catalog loaded");

    if (!libraryStore.load(
        LIBRARY_PATH
    )) {

        logStep("FAIL library load");

        return ErrorScreenV1::show(
            scene,
            "E004",
            Locale::get(Locale::Key::Library_unavailable)
        );
    }

    Locale::set(libraryStore.settings.language);
    imageCache.setPerformanceMode(
        libraryStore.settings.performanceMode
    );

    sceUserServiceInitialize(nullptr);

    sceUserServiceGetInitialUser(
        &userId
    );

    Controller controller;

    if (!controller.Init(userId)) {

        logStep("FAIL controller init");

        return ErrorScreenV1::show(
            scene,
            "E005",
            Locale::get(Locale::Key::Controller_unavailable)
        );
    }

    logStep("controller ok");

    if (!runtime.init(
        database,
        libraryStore
    )) {

        logStep("FAIL runtime init");

        logStep(
            runtime.app.error.c_str()
        );

        return ErrorScreenV1::show(
            scene,
            "E006",
            runtime.app.error.empty() ? Locale::get(Locale::Key::Profile_load_failed) : runtime.app.error
        );
    }

    if (!runtime.app.player.errorMsg.empty())
        logStep(runtime.app.player.errorMsg.c_str());
    if (!runtime.app.playerReady) {
        logStep("Player data unavailable; writes disabled");
        runtime.notifications.push(Notifications::Error,
            Locale::get(Locale::Key::Profile_unavailable), Locale::get(Locale::Key::Progress_saving_disabled));
    }
    refreshProgress(true);

    runtime.app.refresh(
        database,
        libraryStore,
        runtime.stats
    );

    logStep("runtime ready");

    int frame = 0;
    int dirty = 2;

    bool waitForRelease = false;

    std::string previousLibrary =
        libraryStore.encode();

    while (true) {

        input.update(controller);

        bool changed = false;

        bool keyboardWasActive =
            keyboard.active;

        if (keyboard.active) {

            changed =
                runtime.updateInput(
                    input,
                    database,
                    libraryStore,
                    keyboard,
                    imageCache,
                    userId
                );

            if (!keyboard.active)
                waitForRelease = true;

        } else if (waitForRelease) {

            bool held = false;

            for (int i = 0;
                 i < Input::B_COUNT;
                 i++) {

                held = held ||
                    input.held[i];
            }

            if (!held)
                waitForRelease = false;

        } else {

            changed =
                runtime.updateInput(
                    input,
                    database,
                    libraryStore,
                    keyboard,
                    imageCache,
                    userId
                );
        }

        if (runtime.settings.restoreReady) {

            bool restored =
                RestoreV1::apply(
                    runtime.app,
                    runtime.settings,
                    libraryStore,
                    runtime.achievements,
                    imageCache
                );

            if (restored) {

                if (!runtime.progression.load()) {

                    logStep(
                        "FAIL restored XP load"
                    );

                    return 1;
                }

                logStep("restored XP loaded");

                refreshProgress(true);

                runtime.app.refresh(
                    database,
                    libraryStore,
                    runtime.stats
                );

                previousLibrary =
                    libraryStore.encode();

                runtime.notifications.push(
                    Notifications::Success,
                    Locale::get(Locale::Key::Progress_restored),
                    Locale::get(Locale::Key::Saves_loaded)
                );

            } else {

                if (!runtime.app.ready) {

                    logStep(
                        "FAIL unsafe restore state"
                    );

                    return 1;
                }

                runtime.notifications.push(
                    Notifications::Error,
                    Locale::get(Locale::Key::Recovery_error),
                    runtime.app.settings.message
                );
            }

            changed = true;
        }

        if (changed &&
            runtime.app.ready) {

            std::string currentLibrary =
                libraryStore.encode();

            if (
                currentLibrary !=
                previousLibrary
            ) {

                previousLibrary =
                    currentLibrary;

                refreshProgress();

                runtime.app.refresh(
                    database,
                    libraryStore,
                    runtime.stats
                );
            }
        }

        if (keyboardWasActive !=
            keyboard.active) {

            changed = true;
        }

        showErrors();

        if (runtime.updateAnimations())
            changed = true;

        if (changed)
            dirty = 2;

        if (dirty > 0) {

            if (frame == 0)
                logStep("first frame draw begin");

            runtime.draw(
                scene,
                database,
                libraryStore
            );

            if (frame == 0)
                logStep("first frame draw done");

            dirty--;
        }

        if (frame == 0)
            logStep("first frame flip begin");

        scene.SubmitFlip(frame);

        if (frame == 0)
            logStep("first frame flip submitted");

        scene.FrameWait(frame);

        if (frame == 0)
            logStep("first frame wait done");

        scene.FrameBufferSwap();

        if (frame == 0)
            logStep("first frame swap done");

        frame++;
    }

    return 0;
}
