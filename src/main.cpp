#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/stat.h>

#include "graphics.h"
#include "controller.h"

#include "renderer.hpp"
#include "text.hpp"
#include "catalog.hpp"
#include "image_cache.hpp"
#include "library.hpp"
#include "input.hpp"
#include "game_page.hpp"

#include <orbis/UserService.h>

Renderer::Layout layout;

Catalog::Database database;
Images::Cache imageCache;
Lib::Store libraryStore;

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

// User data always lives in /data (the app folder is read-only).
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

void rectangle(
    Scene2D& scene,
    Renderer::Rectangle r,
    Color color
) {
    scene.DrawRectangle(
        r.x, r.y,
        r.width, r.height,
        color
    );
}

void drawSidebar(Scene2D& scene) {

    rectangle(
        scene,
        layout.sidebar(),
        sidebar
    );

    if (!layout.collapsed) {

        titleFont.draw(
            scene,
            "PS4 Library",
            36, 90,
            white, sidebar
        );

    } else {

        regularFont.drawCentered(
            scene,
            "PS4",
            0, 90,
            layout.sidebarWidth(),
            white, sidebar
        );
    }

    const char* shortTabs[] = {
        "H", "C", "L", "P"
    };

    for (int i = 0; i < 4; i++) {

        auto r = layout.navigationItem(i);

        Color bg =
            i == activeTab
            ? accent : sidebar;

        rectangle(scene, r, bg);

        regularFont.drawCentered(
            scene,
            layout.collapsed
                ? shortTabs[i]
                : tabs[i],
            r.x,
            r.y + 55,
            r.width,
            white,
            bg
        );
    }

    auto avatar = layout.avatar();

    rectangle(scene, avatar, accent);

    titleFont.drawCentered(
        scene,
        "P",
        avatar.x,
        avatar.y + 57,
        avatar.width,
        white,
        accent
    );

    if (!layout.collapsed) {

        auto r = layout.profileText();

        regularFont.draw(
            scene,
            "Игрок",
            r.x, r.y + 32,
            white, sidebar
        );

        smallFont.draw(
            scene,
            "Профиль",
            r.x, r.y + 65,
            muted, sidebar
        );
    }
}

void drawFooter(Scene2D& scene) {

    rectangle(
        scene,
        layout.footer(),
        sidebar
    );

    const char* buttons[] = {
        "X", "O", "L3", "L1/R1"
    };

    const char* labels[] = {
        "Выбрать",
        "Назад",
        "Меню",
        "Разделы"
    };

    Color colors[] = {
        blue, red, highlight, secondary
    };

    for (int i = 0; i < 4; i++) {

        auto r = layout.footerItem(i);

        int bw = i == 3 ? 110 : 66;

        Renderer::Rectangle button = {
            r.x,
            r.y + 28,
            bw,
            48
        };

        rectangle(
            scene,
            button,
            colors[i]
        );

        smallFont.drawCentered(
            scene,
            buttons[i],
            button.x,
            button.y + 33,
            bw,
            background,
            colors[i]
        );

        smallFont.draw(
            scene,
            labels[i],
            r.x + bw + 16,
            r.y + 62,
            white,
            sidebar
        );
    }
}

// Footer for the game page: fixed positions, because the sidebar is hidden.
void drawPageFooter(Scene2D& scene) {

    Renderer::Rectangle bar = { 0, 972, 1920, 108 };

    rectangle(scene, bar, sidebar);

    const char* buttons[] = { "X", "O", "D-pad" };
    const char* labels[] = { "Выбрать", "Назад", "Читать" };
    Color colors[] = { blue, red, secondary };
    int widths[] = { 66, 66, 130 };

    for (int i = 0; i < 3; i++) {

        int x = 80 + i * 360;

        Renderer::Rectangle button = { x, 1000, widths[i], 48 };

        rectangle(scene, button, colors[i]);

        smallFont.drawCentered(
            scene,
            buttons[i],
            button.x,
            button.y + 33,
            widths[i],
            background,
            colors[i]
        );

        smallFont.draw(
            scene,
            labels[i],
            x + widths[i] + 16,
            1034,
            white,
            sidebar
        );
    }
}

void drawHeader(
    Scene2D& scene,
    const char* name
) {

    auto r = layout.header();

    titleFont.draw(
        scene,
        name,
        r.x,
        r.y + 53,
        white,
        background
    );
}

void drawCover(
    Scene2D& scene,
    Renderer::Rectangle r,
    const Catalog::Game* game,
    bool focused
) {

    if (focused) {

        Renderer::Rectangle outline = {
            r.x - 5,
            r.y - 5,
            r.width + 10,
            r.height + 10
        };

        rectangle(
            scene,
            outline,
            highlight
        );
    }

    rectangle(scene, r, card);

    if (!game)
        return;

    bool loaded = imageCache.draw(
        scene,
        assetRoot + game->cover,
        r
    );

    if (!loaded) {

        smallFont.drawCentered(
            scene,
            game->name.c_str(),
            r.x,
            r.y + r.height / 2,
            r.width,
            white,
            card
        );
    }
}

void drawCatalog(Scene2D& scene) {

    drawHeader(scene, "Каталог");

    auto search = layout.searchBar();

    rectangle(scene, search, card);

    regularFont.draw(
        scene,
        "Поиск игр...",
        search.x + 24,
        search.y + 45,
        muted, card
    );

    if (database.visibleCount() == 0) {

        regularFont.draw(
            scene,
            "Каталог не загружен",
            layout.contentX(),
            340,
            secondary,
            background
        );

        smallFont.draw(
            scene,
            database.error().c_str(),
            layout.contentX(),
            390,
            muted,
            background
        );

        return;
    }

    int columns = layout.columns();

    int first = scrollRow * columns;

    int visible = columns * 2;

    for (int i = 0; i < visible; i++) {

        int index = first + i;

        const auto* game =
            database.get(index);

        if (!game)
            break;

        drawCover(
            scene,
            layout.cover(i),
            game,
            index == selected
        );
    }
}

void drawHome(Scene2D& scene) {

    drawHeader(scene, "Главная");

    const char* actions[] = {
        "Во что играть?",
        "Рекомендации дня"
    };

    for (int i = 0; i < 2; i++) {

        auto r = layout.homeAction(i);

        Color bg =
            selected == i
            ? accent : card;

        rectangle(scene, r, bg);

        regularFont.drawCentered(
            scene,
            actions[i],
            r.x,
            r.y + 110,
            r.width,
            white,
            bg
        );
    }

    regularFont.draw(
        scene,
        "Рекомендуем тебе",
        layout.contentX(),
        385,
        white,
        background
    );

    regularFont.draw(
        scene,
        "Недавно добавленные",
        layout.contentX(),
        682,
        white,
        background
    );

    const auto& games = database.all();

    for (int section = 0; section < 2; section++) {

        for (int i = 0; i < 8; i++) {

            size_t index = section * 8 + i;

            if (index >= games.size())
                break;

            drawCover(
                scene,
                layout.homeCover(section, i),
                &games[index],
                selected == 2 + section * 8 + i
            );
        }
    }
}

void drawLibrary(Scene2D& scene) {

    drawHeader(scene, "Библиотека");

    const char* filters[] = {
        "Все",
        "В планах",
        "Играю",
        "Прошёл",
        "Бросил",
        "Избранное"
    };

    int width =
        (layout.contentWidth() - 75) / 6;

    for (int i = 0; i < 6; i++) {

        Renderer::Rectangle r = {
            layout.contentX() + i * (width + 15),
            130,
            width,
            65
        };

        Color bg =
            i == selected
            ? accent : card;

        rectangle(scene, r, bg);

        smallFont.drawCentered(
            scene,
            filters[i],
            r.x,
            r.y + 43,
            r.width,
            white,
            bg
        );
    }

    int planned  = libraryStore.countByStatus(Lib::Status::Planned);
    int playing  = libraryStore.countByStatus(Lib::Status::Playing);
    int completed = libraryStore.countByStatus(Lib::Status::Completed);
    int dropped  = libraryStore.countByStatus(Lib::Status::Dropped);
    int favorites = libraryStore.countFavorites();
    int total = (int)libraryStore.entries.size();

    char buf[128];

    std::snprintf(buf, sizeof(buf),
        "Всего: %d   В планах: %d   Играю: %d   Прошёл: %d   Бросил: %d   Избранное: %d",
        total, planned, playing, completed, dropped, favorites);

    smallFont.draw(
        scene,
        buf,
        layout.contentX(),
        230,
        secondary,
        background
    );

    if (total == 0) {

        regularFont.drawCentered(
            scene,
            "Твоя библиотека пока пуста",
            layout.contentX(),
            490,
            layout.contentWidth(),
            secondary,
            background
        );
    } else {

        regularFont.drawCentered(
            scene,
            "Список игр появится в следующем шаге v0.4",
            layout.contentX(),
            490,
            layout.contentWidth(),
            muted,
            background
        );
    }
}

void drawProfile(Scene2D& scene) {

    drawHeader(scene, "Профиль");

    int x = layout.contentX();

    Renderer::Rectangle profile = {
        x, 130,
        layout.contentWidth(), 200
    };

    rectangle(scene, profile, card);

    titleFont.draw(
        scene,
        "Игрок",
        x + 40, 210,
        white, card
    );

    regularFont.draw(
        scene,
        "Настройки",
        x + 40, 280,
        highlight, card
    );

    regularFont.draw(
        scene,
        "Статистика",
        x, 410,
        white, background
    );

    int inLib    = (int)libraryStore.entries.size();
    int completed = libraryStore.countByStatus(Lib::Status::Completed);
    int favorites = libraryStore.countFavorites();

    char s1[64];
    char s2[64];
    char s3[64];
    std::snprintf(s1, sizeof(s1), "В библиотеке: %d", inLib);
    std::snprintf(s2, sizeof(s2), "Пройдено: %d", completed);
    std::snprintf(s3, sizeof(s3), "Избранное: %d", favorites);

    const char* stats[] = { s1, s2, s3 };

    int width =
        (layout.contentWidth() - 40) / 3;

    for (int i = 0; i < 3; i++) {

        Renderer::Rectangle r = {
            x + i * (width + 20),
            440,
            width,
            130
        };

        rectangle(scene, r, card);

        smallFont.drawCentered(
            scene,
            stats[i],
            r.x,
            r.y + 78,
            r.width,
            white,
            card
        );
    }

    regularFont.draw(
        scene,
        "Любимые жанры",
        x, 640,
        white, background
    );

    smallFont.draw(
        scene,
        "Пока нет данных",
        x, 685,
        muted, background
    );

    regularFont.draw(
        scene,
        "Достижения",
        x, 780,
        white, background
    );

    regularFont.draw(
        scene,
        "Активность",
        x, 890,
        white, background
    );
}

std::string joinList(const std::vector<std::string>& items) {

    std::string result;

    for (size_t i = 0; i < items.size(); i++) {

        if (i > 0)
            result += ", ";

        result += items[i];
    }

    return result;
}

void drawGamePage(Scene2D& scene) {

    const Catalog::Game* game = database.findById(page.gameId);

    if (!game)
        return;

    Lib::Entry entry = libraryStore.get(game->id);

    // vertical cover (left)
    Renderer::Rectangle coverRect = { 80, 80, 300, 450 };

    rectangle(scene, coverRect, card);

    if (!imageCache.draw(scene, assetRoot + game->cover, coverRect)) {

        smallFont.drawCentered(
            scene,
            game->name.c_str(),
            coverRect.x,
            coverRect.y + coverRect.height / 2,
            coverRect.width,
            white,
            card
        );
    }

    // horizontal background image (right)
    Renderer::Rectangle imageRect = { 1100, 80, 740, 416 };

    rectangle(scene, imageRect, card);

    imageCache.draw(scene, assetRoot + game->image, imageRect);

    // title, year, rating, genres (middle)
    titleFont.draw(
        scene,
        game->name.c_str(),
        430, 150,
        white, background,
        640
    );

    std::string meta;

    if (game->year > 0)
        meta += std::to_string(game->year);

    if (game->rating > 0.0f) {

        char rating[48];

        std::snprintf(
            rating,
            sizeof(rating),
            "Рейтинг RAWG: %.1f / 5",
            static_cast<double>(game->rating)
        );

        if (!meta.empty())
            meta += "  ·  ";

        meta += rating;
    }

    if (!meta.empty()) {

        regularFont.draw(
            scene,
            meta.c_str(),
            430, 215,
            secondary, background,
            640
        );
    }

    std::string genres = joinList(game->genres);

    if (!genres.empty()) {

        smallFont.draw(
            scene,
            genres.c_str(),
            430, 265,
            muted, background,
            640
        );
    }

    // status and favorite buttons
    Renderer::Rectangle statusButton = { 430, 310, 315, 64 };
    Renderer::Rectangle favoriteButton = { 765, 310, 315, 64 };

    Color statusColor = page.focus == 0 ? accent : card;
    Color favoriteColor = page.focus == 1 ? accent : card;

    rectangle(scene, statusButton, statusColor);
    rectangle(scene, favoriteButton, favoriteColor);

    std::string statusText =
        entry.status == 0
        ? std::string("Добавить в список")
        : std::string("Статус: ") + GamePage::statusLabel(entry.status);

    smallFont.drawCentered(
        scene,
        statusText.c_str(),
        statusButton.x,
        statusButton.y + 42,
        statusButton.width,
        white,
        statusColor
    );

    smallFont.drawCentered(
        scene,
        entry.favorite ? "В избранном" : "В избранное",
        favoriteButton.x,
        favoriteButton.y + 42,
        favoriteButton.width,
        white,
        favoriteColor
    );

    if (saveFailed) {

        smallFont.draw(
            scene,
            "Не удалось сохранить библиотеку",
            430, 415,
            red, background,
            650
        );
    }

    // description panel (bottom)
    Renderer::Rectangle panel = { 80, 560, 1760, 380 };

    rectangle(scene, panel, card);

    if (page.lines.empty()) {

        smallFont.draw(
            scene,
            "Описание отсутствует",
            110, 612,
            muted, card
        );

    } else {

        for (int i = 0; i < GamePage::VISIBLE_LINES; i++) {

            size_t index = static_cast<size_t>(page.descLine + i);

            if (index >= page.lines.size())
                break;

            smallFont.draw(
                scene,
                page.lines[index].c_str(),
                110, 612 + i * 40,
                white, card,
                1700
            );
        }

        if (page.descLine + GamePage::VISIBLE_LINES
            < static_cast<int>(page.lines.size())) {

            smallFont.draw(
                scene,
                "Вниз: ещё",
                1640, 920,
                muted, card,
                180
            );
        }
    }
}

void drawInterface(Scene2D& scene) {

    scene.FrameBufferFill(background);

    if (page.open) {

        drawGamePage(scene);
        drawPageFooter(scene);
        return;
    }

    drawSidebar(scene);

    switch (activeTab) {

        case 0:
            drawHome(scene);
            break;

        case 1:
            drawCatalog(scene);
            break;

        case 2:
            drawLibrary(scene);
            break;

        case 3:
            drawProfile(scene);
            break;
    }

    drawFooter(scene);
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
    }
}

void updateCatalogScroll() {

    int count =
        static_cast<int>(
            database.visibleCount()
        );

    if (count <= 0) {

        selected = 0;
        scrollRow = 0;
        return;
    }

    selected = std::max(
        0,
        std::min(selected, count - 1)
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

    activeTab = page.sourceTab;
    selected = page.sourceSelected;
    scrollRow = page.sourceScroll;

    GamePage::closePage(page);

    if (activeTab == 1)
        updateCatalogScroll();
}

void saveLibrary() {

    saveFailed = !libraryStore.save();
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

int main() {

    Scene2D scene(1920, 1080, 4);

    if (!scene.Init(
        64 * 1024 * 1024,
        2
    )) {

        printf("Graphics init failed\n");
        return 1;
    }

    if (!titleFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-SemiBold.ttf",
        48
    )) {
        return 1;
    }

    if (!regularFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        32
    )) {
        return 1;
    }

    if (!smallFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        26
    )) {
        return 1;
    }

    if (database.load
