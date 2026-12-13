from pathlib import Path

path = Path("src/main.cpp")
code = path.read_text(encoding="utf-8")

if "scene.FrameBufferSwap();" in code:
    print("main.cpp already complete")
    raise SystemExit(0)

marker = "int main() {"

if code.count(marker) != 1:
    raise RuntimeError("Cannot locate main function")

code = code.split(marker, 1)[0]

code += r'''
int main() {

    mkdir(LIBRARY_DIR, 0777);

    FILE* f = std::fopen(
        "/data/ps4lib_boot.log", "w"
    );

    if (f)
        std::fclose(f);

    logStep("start v0.6");

    Scene2D scene(1920, 1080, 4);

    if (!scene.Init(64 * 1024 * 1024, 2))
        return 1;

    scene.SetActiveFrameBuffer(0);

    logStep("graphics ok");

    if (!titleFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-SemiBold.ttf",
        48
    ))
        return 1;

    if (!regularFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        32
    ))
        return 1;

    if (!smallFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        26
    ))
        return 1;

    logStep("fonts ok");

    if (database.load("/data/gamelist/games.json")) {
        assetRoot = "/data/gamelist/";
    } else {
        database.load("/app0/games.json");
        assetRoot = "/app0/";
    }

    logStep("catalog loaded");

    if (!libraryStore.load(LIBRARY_PATH)) {
        logStep("FAIL library load");
        return 1;
    }

    applyTheme();

    catalogView.init(database);

    catalogView.setSort(
        libraryStore.settings.catalogSort,
        database
    );

    refreshLibrary();
    refreshStatistics();

    newestGames = Recommendations::newest(
        database, 8
    );

    sceUserServiceInitialize(nullptr);
    sceUserServiceGetInitialUser(&userId);

    Controller controller;

    if (!controller.Init(userId))
        return 1;

    logStep("controller ok");

    int frame = 0;
    int dirty = 2;

    bool waitForRelease = false;

    while (true) {

        input.update(controller);

        bool changed = false;

        if (keyboard.active) {

            changed = updateKeyboard();

            if (!keyboard.active)
                waitForRelease = true;

        } else if (waitForRelease) {

            if (!input.held[Input::B_X] &&
                !input.held[Input::B_O] &&
                !input.held[Input::B_TRIANGLE]) {

                waitForRelease = false;
            }

        } else if (page.open) {

            changed = updateGamePageInput();

        } else if (
            activeTab == 3 &&
            profileView.confirmRestore
        ) {

            changed = updateProfileInput();

        } else {

            if (input.pressed(Input::B_L3)) {

                layout.toggleSidebar();

                if (activeTab == 1)
                    updateCatalogScroll();

                if (activeTab == 2)
                    libraryView.updateScroll(
                        layout.columns()
                    );

                changed = true;
            }

            if (input.pressed(Input::B_L1)) {
                changeTab(-1);
                changed = true;
            }

            if (input.pressed(Input::B_R1)) {
                changeTab(1);
                changed = true;
            }

            switch (activeTab) {

                case 0:
                    changed =
                        updateHomeInput() || changed;
                    break;

                case 1:
                    changed =
                        updateCatalogInput() || changed;
                    break;

                case 2:
                    changed =
                        updateLibraryInput() || changed;
                    break;

                case 3:
                    changed =
                        updateProfileInput() || changed;
                    break;
            }
        }

        if (changed)
            dirty = 2;

        if (dirty > 0) {

            drawInterface(scene);
            dirty--;
        }

        scene.SubmitFlip(frame);
        scene.FrameWait(frame);
        scene.FrameBufferSwap();

        frame++;
    }

    return 0;
}
'''

assert "scene.SetActiveFrameBuffer(0);" in code
assert "scene.FrameBufferSwap();" in code

path.write_text(code, encoding="utf-8")

print("========== MAIN CPP REPAIRED ==========")
