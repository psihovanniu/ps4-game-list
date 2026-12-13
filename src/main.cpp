
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/stat.h>
#include <ctime>

#include "graphics.h"
#include "controller.h"

#include "renderer.hpp"
#include "text.hpp"
#include "catalog.hpp"
#include "image_cache.hpp"
#include "library.hpp"
#include "library_view.hpp"
#include "input.hpp"
#include "game_page.hpp"

#include <orbis/UserService.h>

Renderer::Layout layout;

Catalog::Database database;
Images::Cache imageCache;
Lib::Store libraryStore;
LibraryView::State libraryView;

Input::State input;
GamePage::State page;

Text::Font titleFont;
Text::Font regularFont;
Text::Font smallFont;

int activeTab = 0;
int selected = 0;
int scrollRow = 0;

int catalogSelected = 0;
int catalogScroll = 0;

std::string assetRoot = "/app0/";

const char* LIBRARY_DIR = "/data/gamelist";
const char* LIBRARY_PATH = "/data/gamelist/library.json";

bool saveFailed = false;

Color background = {16, 16, 24};
Color sidebar = {24, 24, 34};
Color card = {34, 34, 48};
Color border = {48, 48, 61};
Color accent = {112, 69, 212};
Color highlight = {167, 139, 250};
Color white = {245, 245, 247};
Color secondary = {185, 185, 201};
Color muted = {153, 153, 170};
Color blue = {113, 154, 255};
Color red = {237, 116, 125};

const char* tabs[] = {
    "Главная",
    "Каталог",
    "Библиотека",
    "Профиль"
};

static void logStep(const char* msg);

#include "views_main.hpp"
#include "views_page.hpp"

void refreshLibrary() {

    libraryView.rebuild(database, libraryStore);
    libraryView.updateScroll(layout.columns());
}

void changeTab(int direction) {

    if (activeTab == 1) {
        catalogSelected = selected;
        catalogScroll = scrollRow;
    }

    activeTab = (activeTab + direction + 4) % 4;

    selected = 0;
    scrollRow = 0;

    if (activeTab == 1) {
        selected = catalogSelected;
        scrollRow = catalogScroll;
    }

    if (activeTab == 2) {
        refreshLibrary();
    }
}

void updateCatalogScroll() {

    int count = static_cast<int>(
        database.visibleCount()
    );

    if (count <= 0) {
        selected = 0;
        scrollRow = 0;
        return;
    }

    selected = std::max(
        0, std::min(selected, count - 1)
    );

    int columns = layout.columns();
    int row = selected / columns;

    if (row < scrollRow)
        scrollRow = row;

    if (row >= scrollRow + 2)
        scrollRow = row - 1;

    int totalRows =
        (count + columns - 1) / columns;

    scrollRow = std::max(
        0,
        std::min(
            scrollRow,
            std::max(0, totalRows - 2)
        )
    );
}

void openGamePage(const Catalog::Game* game) {

    if (!game)
        return;

    GamePage::openPage(
        page,
        smallFont,
        game->id,
        game->description,
        activeTab,
        selected,
        scrollRow,
        1700
    );
}

void closeGamePage() {

    int previousGameId = page.gameId;

    activeTab = page.sourceTab;
    selected = page.sourceSelected;
    scrollRow = page.sourceScroll;

    GamePage::closePage(page);

    if (activeTab == 1)
        updateCatalogScroll();

    if (activeTab == 2) {

        refreshLibrary();

        for (int i = 0; i < libraryView.count(); i++) {

            if (libraryView.games[i]->id == previousGameId) {
                libraryView.selected = i;
                break;
            }
        }

        libraryView.updateScroll(layout.columns());
    }
}

void saveLibrary() {

    saveFailed = !libraryStore.save();

    if (saveFailed)
        logStep("FAIL library save");
}

void removeEmptyEntry(int id) {

    auto it = libraryStore.entries.find(id);

    if (it != libraryStore.entries.end() &&
        it->second.status == 0 &&
        !it->second.favorite) {

        libraryStore.entries.erase(it);
    }
}

void cycleStatus(int id) {

    Lib::Entry entry = libraryStore.get(id);

    int next = GamePage::nextStatus(entry.status);

    libraryStore.setStatus(
        id,
        static_cast<Lib::Status>(next)
    );

    removeEmptyEntry(id);
    saveLibrary();
}

void toggleFavorite(int id) {

    libraryStore.toggleFavorite(id);

    removeEmptyEntry(id);
    saveLibrary();
}

bool updateLibraryInput() {

    bool changed = false;
    int columns = layout.columns();

    if (!libraryView.gridFocused) {

        if (input.repeat(Input::B_LEFT)) {

            libraryView.setFilter(
                libraryView.filter - 1,
                database,
                libraryStore
            );

            changed = true;
        }

        if (input.repeat(Input::B_RIGHT)) {

            libraryView.setFilter(
                libraryView.filter + 1,
                database,
                libraryStore
            );

            changed = true;
        }

        if (input.pressed(Input::B_DOWN) ||
            input.pressed(Input::B_X)) {

            if (libraryView.count() > 0) {

                libraryView.gridFocused = true;
                libraryView.updateScroll(columns);

                changed = true;
            }
        }

    } else {

        if (input.repeat(Input::B_LEFT)) {
            libraryView.move(-1, columns);
            changed = true;
        }

        if (input.repeat(Input::B_RIGHT)) {
            libraryView.move(1, columns);
            changed = true;
        }

        if (input.repeat(Input::B_UP)) {

            if (libraryView.selected < columns) {

                libraryView.gridFocused = false;

            } else {

                libraryView.move(-columns, columns);
            }

            changed = true;
        }

        if (input.repeat(Input::B_DOWN)) {

            if (libraryView.gridFocused) {
                libraryView.move(columns, columns);
                changed = true;
            }
        }

        if (input.pressed(Input::B_O)) {

            libraryView.gridFocused = false;
            changed = true;
        }

        if (input.pressed(Input::B_X) &&
            libraryView.gridFocused) {

            openGamePage(libraryView.current());
            changed = true;
        }
    }

    return changed;
}

static void logStep(const char* msg) {

    FILE* f = std::fopen(
        "/data/ps4lib_boot.log", "a"
    );

    if (!f)
        return;

    std::fprintf(
        f,
        "[%ld] %s\n",
        static_cast<long>(std::time(nullptr)),
        msg
    );

    std::fclose(f);
}

int main() {

    mkdir(LIBRARY_DIR, 0777);

    {
        FILE* f = std::fopen(
            "/data/ps4lib_boot.log", "w"
        );

        if (f)
            std::fclose(f);
    }

    logStep("start v0.5");

    Scene2D scene(1920, 1080, 4);

    if (!scene.Init(64 * 1024 * 1024, 2)) {

        logStep("FAIL graphics init");
        return 1;
    }

    // ВАЖНО: исправление вылета CE-34878-0.
    scene.SetActiveFrameBuffer(0);

    logStep("graphics ok");

    if (!titleFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-SemiBold.ttf",
        48
    )) {
        logStep("FAIL title font");
        return 1;
    }

    if (!regularFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        32
    )) {
        logStep("FAIL regular font");
        return 1;
    }

    if (!smallFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        26
    )) {
        logStep("FAIL small font");
        return 1;
    }

    logStep("fonts ok");

    if (database.load("/data/gamelist/games.json")) {

        assetRoot = "/data/gamelist/";

    } else {

        database.load("/app0/games.json");
        assetRoot = "/app0/";
    }

    {
        char msg[160];

        std::snprintf(
            msg,
            sizeof(msg),
            "catalog games=%zu root=%s",
            database.count(),
            assetRoot.c_str()
        );

        logStep(msg);
    }

    if (!libraryStore.load(LIBRARY_PATH)) {

        logStep("FAIL library load");

        printf(
            "Library load failed: %s\n",
            libraryStore.errorMsg.c_str()
        );

        // Не перезаписываем повреждённое сохранение.
        return 1;
    }

    refreshLibrary();

    logStep("library ok");

    int userId = 0;

    sceUserServiceInitialize(nullptr);
    sceUserServiceGetInitialUser(&userId);

    Controller controller;

    if (!controller.Init(userId)) {

        logStep("FAIL controller init");
        return 1;
    }

    logStep("controller ok, entering loop");

    int frame = 0;
    int dirty = 2;

    while (true) {

        input.update(controller);

        int oldTab = activeTab;
        int oldSelected = selected;
        int oldScroll = scrollRow;

        bool oldCollapsed = layout.collapsed;
        bool oldPage = page.open;
        bool changed = false;

        if (page.open) {

            const Catalog::Game* game =
                database.findById(page.gameId);

            if (!game || input.pressed(Input::B_O)) {

                closeGamePage();

            } else {

                if (input.pressed(Input::B_LEFT)) {

                    page.focus = 0;
                    changed = true;
                }

                if (input.pressed(Input::B_RIGHT)) {

                    page.focus = 1;
                    changed = true;
                }

                if (input.repeat(Input::B_UP)) {

                    GamePage::scrollDescription(page, -1);
                    changed = true;
                }

                if (input.repeat(Input::B_DOWN)) {

                    GamePage::scrollDescription(page, 1);
                    changed = true;
                }

                if (input.pressed(Input::B_X)) {

                    if (page.focus == 0)
                        cycleStatus(game->id);
                    else
                        toggleFavorite(game->id);

                    changed = true;
                }
            }

        } else {

            if (input.pressed(Input::B_L3)) {

                layout.toggleSidebar();

                if (activeTab == 1) {

                    scrollRow =
                        selected / layout.columns();

                    updateCatalogScroll();
                }

                if (activeTab == 2) {

                    libraryView.updateScroll(
                        layout.columns()
                    );
                }
            }

            if (input.pressed(Input::B_L1))
                changeTab(-1);

            if (input.pressed(Input::B_R1))
                changeTab(1);

            if (activeTab == 1) {

                int columns = layout.columns();

                if (input.repeat(Input::B_LEFT))
                    selected--;

                if (input.repeat(Input::B_RIGHT))
                    selected++;

                if (input.repeat(Input::B_UP))
                    selected -= columns;

                if (input.repeat(Input::B_DOWN))
                    selected += columns;

                updateCatalogScroll();

                if (input.pressed(Input::B_X))
                    openGamePage(database.get(selected));

            } else if (activeTab == 0) {

                if (input.repeat(Input::B_LEFT))
                    selected--;

                if (input.repeat(Input::B_RIGHT))
                    selected++;

                if (input.repeat(Input::B_UP)) {

                    if (selected >= 10)
                        selected -= 8;

                    else if (selected >= 2)
                        selected = selected < 6 ? 0 : 1;
                }

                if (input.repeat(Input::B_DOWN)) {

                    if (selected < 2)
                        selected = selected == 0 ? 2 : 6;

                    else if (selected < 10)
                        selected += 8;
                }

                selected = std::max(
                    0, std::min(selected, 17)
                );

                if (input.pressed(Input::B_X) &&
                    selected >= 2) {

                    const auto& games = database.all();

                    size_t index =
                        static_cast<size_t>(selected - 2);

                    if (index < games.size())
                        openGamePage(&games[index]);
                }

            } else if (activeTab == 2) {

                if (updateLibraryInput())
                    changed = true;
            }
        }

        if (changed ||
            oldTab != activeTab ||
            oldSelected != selected ||
            oldScroll != scrollRow ||
            oldCollapsed != layout.collapsed ||
            oldPage != page.open) {

            dirty = 2;
        }

        if (dirty > 0) {

            if (frame < 4)
                logStep("draw begin");

            drawInterface(scene);

            dirty--;

            if (frame < 4)
                logStep("draw done");
        }

        scene.SubmitFlip(frame);
        scene.FrameWait(frame);
        scene.FrameBufferSwap();

        frame++;
    }

    return 0;
}
