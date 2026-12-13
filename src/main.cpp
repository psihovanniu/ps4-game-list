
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
#include "catalog_view.hpp"
#include "image_cache.hpp"
#include "library.hpp"
#include "library_view.hpp"
#include "input.hpp"
#include "game_page.hpp"
#include "keyboard.hpp"
#include "recommendations.hpp"

#include <orbis/UserService.h>

Renderer::Layout layout;

Catalog::Database database;
CatalogView::State catalogView;

Images::Cache imageCache;

Lib::Store libraryStore;
LibraryView::State libraryView;

Keyboard::State keyboard;

Recommendations::Statistics playerStats;

std::vector<const Catalog::Game*> recommendedGames;
std::vector<const Catalog::Game*> newestGames;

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

int userId = 0;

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

#include "views_profile.hpp"

ProfileView::State profileView;

#include "views_main.hpp"
#include "views_page.hpp"

// ========================================
// ДИАГНОСТИКА
// ========================================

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

// ========================================
// НАСТРОЙКИ
// ========================================

void applyTheme() {

    switch (libraryStore.settings.theme) {

        case 1:
            accent = {37, 99, 235};
            highlight = {147, 197, 253};
            break;

        case 2:
            accent = {5, 150, 105};
            highlight = {110, 231, 183};
            break;

        default:
            accent = {112, 69, 212};
            highlight = {167, 139, 250};
            break;
    }
}

void refreshStatistics() {

    playerStats = Recommendations::calculate(
        database,
        libraryStore
    );

    recommendedGames = Recommendations::recommend(
        database,
        libraryStore,
        8
    );
}

void refreshLibrary() {

    libraryView.rebuild(
        database,
        libraryStore
    );

    libraryView.updateScroll(
        layout.columns()
    );
}

void saveLibrary() {

    saveFailed = !libraryStore.save();

    if (saveFailed)
        logStep("FAIL library save");

    refreshStatistics();
    refreshLibrary();
}

// ========================================
// КАТАЛОГ
// ========================================

void updateCatalogScroll() {

    int count = catalogView.count();

    if (count <= 0) {

        selected = 0;
        scrollRow = 0;

        return;
    }

    selected = std::clamp(
        selected, 0, count - 1
    );

    int columns = layout.columns();

    int row = selected / columns;

    if (row < scrollRow)
        scrollRow = row;

    if (row >= scrollRow + 2)
        scrollRow = row - 1;

    int totalRows =
        (count + columns - 1) / columns;

    scrollRow = std::clamp(
        scrollRow,
        0,
        std::max(0, totalRows - 2)
    );
}

void resetCatalogPosition() {

    selected = 0;
    scrollRow = 0;

    catalogSelected = 0;
    catalogScroll = 0;
}

void changeTab(int direction) {

    if (activeTab == 1) {

        catalogSelected = selected;
        catalogScroll = scrollRow;
    }

    activeTab =
        (activeTab + direction + 4) % 4;

    selected = 0;
    scrollRow = 0;

    if (activeTab == 1) {

        selected = catalogSelected;
        scrollRow = catalogScroll;

        updateCatalogScroll();
    }

    if (activeTab == 2)
        refreshLibrary();

    if (activeTab == 3)
        profileView.confirmRestore = false;
}

// ========================================
// СТРАНИЦА ИГРЫ
// ========================================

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

    int previousId = page.gameId;

    activeTab = page.sourceTab;
    selected = page.sourceSelected;
    scrollRow = page.sourceScroll;

    GamePage::closePage(page);

    if (activeTab == 1)
        updateCatalogScroll();

    if (activeTab == 2) {

        refreshLibrary();

        for (int i = 0;
             i < libraryView.count();
             i++) {

            if (libraryView.games[i]->id ==
                previousId) {

                libraryView.selected = i;
                break;
            }
        }

        libraryView.updateScroll(
            layout.columns()
        );
    }
}

void cycleStatus(int id) {

    int next = GamePage::nextStatus(
        libraryStore.get(id).status
    );

    libraryStore.setStatus(
        id,
        static_cast<Lib::Status>(next)
    );

    libraryStore.removeEmpty(id);

    saveLibrary();
}

void toggleFavorite(int id) {

    libraryStore.toggleFavorite(id);

    libraryStore.removeEmpty(id);

    saveLibrary();
}

void changeRating(int id, int delta) {

    int rating = libraryStore.get(id).rating;

    rating = (rating + delta + 11) % 11;

    libraryStore.setRating(id, rating);

    libraryStore.removeEmpty(id);

    saveLibrary();
}

// ========================================
// КЛАВИАТУРА
// ========================================

bool openKeyboard(
    Keyboard::Purpose purpose,
    const std::string& value,
    int gameId = 0
) {

    if (!keyboard.open(
        userId,
        purpose,
        value,
        gameId
    )) {

        logStep("FAIL keyboard open");

        profileView.message =
            "Не удалось открыть клавиатуру";

        return false;
    }

    return true;
}

bool updateKeyboard() {

    Keyboard::Result result =
        keyboard.update();

    if (result == Keyboard::Running)
        return false;

    if (result == Keyboard::Accepted) {

        switch (keyboard.purpose) {

            case Keyboard::Search:

                catalogView.setQuery(
                    keyboard.value,
                    database
                );

                resetCatalogPosition();

                break;

            case Keyboard::ProfileName:

                libraryStore.profile.name =
                    keyboard.value.empty()
                        ? "Игрок"
                        : keyboard.value;

                saveLibrary();

                break;

            case Keyboard::GameNotes:

                if (database.findById(
                    keyboard.gameId
                )) {

                    libraryStore.setNotes(
                        keyboard.gameId,
                        keyboard.value
                    );

                    libraryStore.removeEmpty(
                        keyboard.gameId
                    );

                    saveLibrary();
                }

                break;

            default:
                break;
        }
    }

    if (result == Keyboard::Failed)
        logStep("FAIL keyboard update");

    keyboard.resetResult();

    return true;
}

// ========================================
// УПРАВЛЕНИЕ СТРАНИЦЕЙ ИГРЫ
// ========================================

bool updateGamePageInput() {

    const auto* game =
        database.findById(page.gameId);

    if (!game ||
        input.pressed(Input::B_O)) {

        closeGamePage();

        return true;
    }

    bool changed = false;

    if (input.pressed(Input::B_LEFT)) {

        page.focus &= ~1;
        changed = true;
    }

    if (input.pressed(Input::B_RIGHT)) {

        page.focus |= 1;
        changed = true;
    }

    if (input.pressed(Input::B_UP)) {

        page.focus = std::max(
            0, page.focus - 2
        );

        changed = true;
    }

    if (input.pressed(Input::B_DOWN)) {

        page.focus = std::min(
            3, page.focus + 2
        );

        changed = true;
    }

    if (input.repeat(Input::B_L1)) {

        GamePage::scrollDescription(
            page, -1
        );

        changed = true;
    }

    if (input.repeat(Input::B_R1)) {

        GamePage::scrollDescription(
            page, 1
        );

        changed = true;
    }

    if (input.pressed(Input::B_X)) {

        switch (page.focus) {

            case 0:
                cycleStatus(game->id);
                break;

            case 1:
                toggleFavorite(game->id);
                break;

            case 2:
                changeRating(game->id, 1);
                break;

            case 3:

                openKeyboard(
                    Keyboard::GameNotes,
                    libraryStore.get(game->id).notes,
                    game->id
                );

                break;
        }

        changed = true;
    }

    if (page.focus == 2 &&
        input.pressed(Input::B_SQUARE)) {

        changeRating(game->id, -1);

        changed = true;
    }

    return changed;
}

// ========================================
// УПРАВЛЕНИЕ КАТАЛОГОМ
// ========================================

bool updateCatalogInput() {

    if (input.pressed(Input::B_TRIANGLE)) {

        openKeyboard(
            Keyboard::Search,
            catalogView.query
        );

        return true;
    }

    if (input.pressed(Input::B_SQUARE)) {

        int count = static_cast<int>(
            catalogView.genres.size()
        );

        if (count > 0) {

            int next =
                (catalogView.genreIndex() + 1)
                % count;

            catalogView.setGenre(
                next, database
            );

            resetCatalogPosition();
        }

        return true;
    }

    if (input.pressed(Input::B_O)) {

        catalogView.nextSort(database);

        libraryStore.settings.catalogSort =
            catalogView.sort;

        resetCatalogPosition();

        saveLibrary();

        return true;
    }

    int columns = layout.columns();

    bool changed = false;

    if (input.repeat(Input::B_LEFT)) {
        selected--;
        changed = true;
    }

    if (input.repeat(Input::B_RIGHT)) {
        selected++;
        changed = true;
    }

    if (input.repeat(Input::B_UP)) {
        selected -= columns;
        changed = true;
    }

    if (input.repeat(Input::B_DOWN)) {
        selected += columns;
        changed = true;
    }

    updateCatalogScroll();

    if (input.pressed(Input::B_X)) {

        openGamePage(
            catalogView.get(selected)
        );

        changed = true;
    }

    return changed;
}

// ========================================
// УПРАВЛЕНИЕ ГЛАВНОЙ
// ========================================

bool updateHomeInput() {

    int old = selected;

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

    selected = std::clamp(
        selected, 0, 17
    );

    if (input.pressed(Input::B_X)) {

        if (selected == 0) {

            openGamePage(
                Recommendations::randomGame(
                    database,
                    libraryStore
                )
            );

        } else if (selected == 1) {

            refreshStatistics();

            if (!recommendedGames.empty())
                selected = 2;

        } else if (selected < 10) {

            size_t index =
                static_cast<size_t>(selected - 2);

            if (index < recommendedGames.size())
                openGamePage(recommendedGames[index]);

        } else {

            size_t index =
                static_cast<size_t>(selected - 10);

            if (index < newestGames.size())
                openGamePage(newestGames[index]);
        }

        return true;
    }

    return old != selected;
}

// ========================================
// УПРАВЛЕНИЕ БИБЛИОТЕКОЙ
// ========================================

bool updateLibraryInput() {

    int columns = layout.columns();

    bool changed = false;

    if (input.pressed(Input::B_SQUARE)) {

        libraryView.nextSort(
            database,
            libraryStore
        );

        libraryView.updateScroll(columns);

        saveLibrary();

        return true;
    }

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

            if (libraryView.selected < columns)
                libraryView.gridFocused = false;

            else
                libraryView.move(-columns, columns);

            changed = true;
        }

        if (input.repeat(Input::B_DOWN) &&
            libraryView.gridFocused) {

            libraryView.move(columns, columns);

            changed = true;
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

// ========================================
// УПРАВЛЕНИЕ ПРОФИЛЕМ
// ========================================

bool updateProfileInput() {

    if (profileView.confirmRestore) {

        if (input.pressed(Input::B_O)) {

            profileView.confirmRestore = false;

            return true;
        }

        if (input.pressed(Input::B_X)) {

            profileView.confirmRestore = false;

            if (libraryStore.restoreBackup()) {

                profileView.message =
                    "Сохранение восстановлено";

                saveFailed = false;

                applyTheme();

                catalogView.setSort(
                    libraryStore.settings.catalogSort,
                    database
                );

                resetCatalogPosition();

                refreshLibrary();
                refreshStatistics();

            } else {

                profileView.message =
                    "Ошибка восстановления";
            }

            return true;
        }

        return false;
    }

    if (input.pressed(Input::B_TRIANGLE)) {

        profileView.section =
            (profileView.section + 1) % 3;

        profileView.selected = 0;

        profileView.message.clear();

        return true;
    }

    if (input.pressed(Input::B_O)) {

        profileView.section = 0;
        profileView.selected = 0;

        return true;
    }

    bool changed = false;

    if (profileView.section == 0) {

        if (input.pressed(Input::B_LEFT)) {

            profileView.selected = 0;
            changed = true;
        }

        if (input.pressed(Input::B_RIGHT)) {

            profileView.selected = 1;
            changed = true;
        }

        if (input.pressed(Input::B_X)) {

            if (profileView.selected == 0) {

                openKeyboard(
                    Keyboard::ProfileName,
                    libraryStore.profile.name
                );

            } else {

                libraryStore.profile.avatar =
                    (libraryStore.profile.avatar + 1)
                    % 8;

                saveLibrary();
            }

            changed = true;
        }
    }

    if (profileView.section == 2) {

        if (input.repeat(Input::B_UP)) {

            profileView.selected--;

            changed = true;
        }

        if (input.repeat(Input::B_DOWN)) {

            profileView.selected++;

            changed = true;
        }

        profileView.selected = std::clamp(
            profileView.selected, 0, 5
        );

        if (input.pressed(Input::B_X)) {

            auto& settings =
                libraryStore.settings;

            switch (profileView.selected) {

                case 0:

                    settings.autoBackup =
                        !settings.autoBackup;

                    saveLibrary();

                    break;

                case 1:

                    settings.performanceMode =
                        !settings.performanceMode;

                    imageCache.clear();

                    saveLibrary();

                    break;

                case 2:

                    settings.showFPS =
                        !settings.showFPS;

                    saveLibrary();

                    break;

                case 3:

                    settings.theme =
                        (settings.theme + 1) % 3;

                    applyTheme();

                    saveLibrary();

                    break;

                case 4:

                    profileView.message =
                        libraryStore.backup()
                        ? "Резервная копия создана"
                        : "Ошибка создания копии";

                    break;

                case 5:

                    profileView.confirmRestore = true;

                    break;
            }

            changed = true;
        }
    }

    return changed;
}

// ========================================
// ЗАПУСК
// ========================================

int main() {

    mkdir(LIBRARY_DIR, 0777);

    {
        FILE* f = std::fopen(
            "/data/ps4lib_boot.log", "w"
        );

        if (f)
            std::fclose(f);
    }

    logStep("start v0.6");

    Scene2D scene(1920, 1080, 4);

    if (!scene.Init(
        64 * 1024 * 1024, 2
    )) {

        logStep("FAIL graphics init");

        return 1;
    }

    // Не удалять: исправление CE-34878-0.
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
        "/app0/assets/fonts/Monts
