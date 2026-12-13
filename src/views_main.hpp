
#pragma once

void rectangle(
    Scene2D& scene,
    Renderer::Rectangle r,
    Color color
) {

    int x1 = std::max(0, r.x);
    int y1 = std::max(0, r.y);
    int x2 = std::min(1920, r.x + r.width);
    int y2 = std::min(1080, r.y + r.height);

    if (x2 <= x1 || y2 <= y1)
        return;

    scene.DrawRectangle(
        x1, y1,
        x2 - x1,
        y2 - y1,
        color
    );
}

void drawHeader(
    Scene2D& scene,
    const char* name
) {

    auto r = layout.header();

    titleFont.draw(
        scene,
        name,
        r.x, r.y + 53,
        white,
        background,
        r.width
    );
}

#include "views_profile.hpp"

// ========================================
// БОКОВАЯ ПАНЕЛЬ
// ========================================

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
            white,
            sidebar
        );

        smallFont.draw(
            scene,
            "v0.6",
            36, 135,
            muted,
            sidebar
        );

    } else {

        regularFont.drawCentered(
            scene,
            "PS4",
            0, 90,
            layout.sidebarWidth(),
            white,
            sidebar
        );
    }

    const char* shortTabs[] = {
        "H", "C", "L", "P"
    };

    for (int i = 0; i < 4; i++) {

        auto r = layout.navigationItem(i);

        Color bg =
            i == activeTab
                ? accent
                : sidebar;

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

    ProfileView::drawAvatar(
        scene,
        layout.avatar(),
        libraryStore.profile.avatar
    );

    if (!layout.collapsed) {

        auto r = layout.profileText();

        regularFont.draw(
            scene,
            libraryStore.profile.name.c_str(),
            r.x,
            r.y + 32,
            white,
            sidebar,
            r.width
        );

        smallFont.draw(
            scene,
            "Профиль",
            r.x,
            r.y + 65,
            muted,
            sidebar,
            r.width
        );
    }
}

// ========================================
// ПОДСКАЗКИ УПРАВЛЕНИЯ
// ========================================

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
        blue,
        red,
        highlight,
        secondary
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
            sidebar,
            std::max(1, r.width - bw - 16)
        );
    }
}

void drawPageFooter(Scene2D& scene) {

    rectangle(
        scene,
        {0, 972, 1920, 108},
        sidebar
    );

    const char* buttons[] = {
        "X", "O", "D-pad", "L1/R1"
    };

    const char* labels[] = {
        "Выбрать",
        "Назад",
        "Кнопки",
        "Описание"
    };

    Color colors[] = {
        blue,
        red,
        secondary,
        highlight
    };

    int widths[] = {
        66, 66, 130, 110
    };

    for (int i = 0; i < 4; i++) {

        int x = 80 + i * 450;

        Renderer::Rectangle button = {
            x,
            1000,
            widths[i],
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
            sidebar,
            280
        );
    }
}

// ========================================
// ОБЛОЖКИ
// ========================================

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
            r.x + 5,
            r.y + r.height / 2,
            r.width - 10,
            white,
            card
        );
    }
}

// ========================================
// КАТАЛОГ V0.6
// ========================================

void drawCatalog(Scene2D& scene) {

    drawHeader(scene, "Каталог");

    int x = layout.contentX();
    int w = layout.contentWidth();

    Renderer::Rectangle search = {
        x,
        110,
        w,
        55
    };

    rectangle(scene, search, card);

    std::string searchText =
        catalogView.query.empty()
            ? "Triangle: поиск игр..."
            : "Поиск: " + catalogView.query;

    smallFont.draw(
        scene,
        searchText.c_str(),
        search.x + 20,
        search.y + 37,
        catalogView.query.empty()
            ? muted
            : white,
        card,
        search.width - 40
    );

    std::string filters =
        std::string("Square: ") +
        catalogView.currentGenre() +
        "  |  O: " +
        CatalogView::sortName(catalogView.sort);

    smallFont.draw(
        scene,
        filters.c_str(),
        x,
        198,
        secondary,
        background,
        w
    );

    char info[96];

    std::snprintf(
        info,
        sizeof(info),
        "Найдено: %d / %zu",
        catalogView.count(),
        database.count()
    );

    smallFont.draw(
        scene,
        info,
        x,
        230,
        muted,
        background,
        w
    );

    if (catalogView.count() == 0) {

        regularFont.drawCentered(
            scene,
            "Игры не найдены",
            x,
            450,
            w,
            white,
            background
        );

        smallFont.drawCentered(
            scene,
            "Измени запрос или жанр",
            x,
            500,
            w,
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
            catalogView.get(index);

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

// ========================================
// ГЛАВНАЯ V0.6
// ========================================

void drawHome(Scene2D& scene) {

    drawHeader(scene, "Главная");

    const char* actions[] = {
        "Во что играть?",
        "Рекомендации"
    };

    for (int i = 0; i < 2; i++) {

        auto r = layout.homeAction(i);

        Color bg =
            selected == i
                ? accent
                : card;

        rectangle(scene, r, bg);

        regularFont.drawCentered(
            scene,
            actions[i],
            r.x,
            r.y + 90,
            r.width,
            white,
            bg
        );

        smallFont.drawCentered(
            scene,
            i == 0
                ? "Случайная игра"
                : "Подборка по твоим вкусам",
            r.x,
            r.y + 140,
            r.width,
            secondary,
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
        "Новые игры",
        layout.contentX(),
        682,
        white,
        background
    );

    for (int section = 0; section < 2; section++) {

        const auto& games =
            section == 0
                ? recommendedGames
                : newestGames;

        for (int i = 0; i < 8; i++) {

            if (i >= static_cast<int>(games.size()))
                break;

            drawCover(
                scene,
                layout.homeCover(section, i),
                games[i],
                selected == 2 + section * 8 + i
            );
        }

        if (games.empty()) {

            smallFont.draw(
                scene,
                "Нет подходящих игр",
                layout.contentX(),
                section == 0 ? 470 : 770,
                muted,
                background
            );
        }
    }
}

// ========================================
// ЛИЧНАЯ БИБЛИОТЕКА V0.6
// ========================================

void drawLibrary(Scene2D& scene) {

    drawHeader(scene, "Моя библиотека");

    int counts[6] = {

        static_cast<int>(
            libraryStore.entries.size()
        ),

        libraryStore.countByStatus(
            Lib::Status::Planned
        ),

        libraryStore.countByStatus(
            Lib::Status::Playing
        ),

        libraryStore.countByStatus(
            Lib::Status::Completed
        ),

        libraryStore.countByStatus(
            Lib::Status::Dropped
        ),

        libraryStore.countFavorites()
    };

    int width =
        (layout.contentWidth() - 75) / 6;

    for (int i = 0; i < 6; i++) {

        Renderer::Rectangle r = {
            layout.contentX() + i * (width + 15),
            120,
            width,
            65
        };

        bool active =
            i == libraryView.filter;

        Color bg =
            active ? accent : card;

        if (active && !libraryView.gridFocused) {

            rectangle(
                scene,
                {
                    r.x - 3,
                    r.y - 3,
                    r.width + 6,
                    r.height + 6
                },
                highlight
            );
        }

        rectangle(scene, r, bg);

        char label[96];

        std::snprintf(
            label,
            sizeof(label),
            "%s (%d)",
            LibraryView::filterName(i),
            counts[i]
        );

        smallFont.drawCentered(
            scene,
            label,
            r.x,
            r.y + 43,
            r.width,
            white,
            bg
        );
    }

    char info[256];

    std::snprintf(
        info,
        sizeof(info),
        "%s: %d | Square: %s",
        LibraryView::filterName(
            libraryView.filter
        ),
        libraryView.count(),
        libraryView.currentSort()
    );

    smallFont.draw(
        scene,
        info,
        layout.contentX(),
        220,
        secondary,
        background,
        layout.contentWidth() - 140
    );

    if (libraryView.count() == 0) {

        regularFont.drawCentered(
            scene,
            "В этой категории пока нет игр",
            layout.contentX(),
            470,
            layout.contentWidth(),
            white,
            background
        );

        smallFont.drawCentered(
            scene,
            "Добавь игру через каталог",
            layout.contentX(),
            520,
            layout.contentWidth(),
            muted,
            background
        );

        return;
    }

    int columns = layout.columns();

    int first =
        libraryView.scrollRow * columns;

    int visible = columns * 2;

    for (int i = 0; i < visible; i++) {

        int index = first + i;

        if (index >= libraryView.count())
            break;

        const Catalog::Game* game =
            libraryView.games[index];

        if (!game)
            continue;

        auto r = layout.cover(i);

        bool focused =
            libraryView.gridFocused &&
            index == libraryView.selected;

        drawCover(
            scene,
            r,
            game,
            focused
        );

        Lib::Entry entry =
            libraryStore.get(game->id);

        Renderer::Rectangle label = {
            r.x,
            r.y + r.height - 65,
            r.width,
            65
        };

        rectangle(scene, label, card);

        smallFont.draw(
            scene,
            game->name.c_str(),
            label.x + 8,
            label.y + 26,
            white,
            card,
            label.width - 16
        );

        std::string status =
            LibraryView::statusName(
                entry.status
            );

        if (status.empty()) {

            if (entry.favorite)
                status = "Избранное";

            else if (!entry.notes.empty())
                status = "Заметка";

            else
                status = "Оценено";
        }

        if (entry.rating > 0) {

            status += " | ";

            status += std::to_string(
                entry.rating
            );

            status += "/10";
        }

        smallFont.draw(
            scene,
            status.c_str(),
            label.x + 8,
            label.y + 54,
            highlight,
            card,
            label.width - 16
        );

        if (entry.favorite) {

            Renderer::Rectangle favorite = {
                r.x + r.width - 42,
                r.y + 8,
                34,
                34
            };

            rectangle(
                scene,
                favorite,
                accent
            );

            smallFont.drawCentered(
                scene,
                "+",
                favorite.x,
                favorite.y + 25,
                favorite.width,
                white,
                accent
            );
        }
    }

    if (libraryView.gridFocused) {

        char position[64];

        std::snprintf(
            position,
            sizeof(position),
            "%d / %d",
            libraryView.selected + 1,
            libraryView.count()
        );

        smallFont.draw(
            scene,
            position,
            layout.contentX() +
                layout.contentWidth() - 130,
            220,
            secondary,
            background,
            130
        );
    }
}

// ========================================
// ПРОФИЛЬ V0.6
// ========================================

void drawProfile(Scene2D& scene) {

    ProfileView::draw(
        scene,
        profileView,
        playerStats
    );
}
