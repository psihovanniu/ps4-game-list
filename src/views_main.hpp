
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
        x2 - x1, y2 - y1,
        color
    );
}

void drawSidebar(Scene2D& scene) {

    rectangle(scene, layout.sidebar(), sidebar);

    if (!layout.collapsed) {
        titleFont.draw(
            scene, "PS4 Library",
            36, 90, white, sidebar
        );
    } else {
        regularFont.drawCentered(
            scene, "PS4",
            0, 90, layout.sidebarWidth(),
            white, sidebar
        );
    }

    const char* shortTabs[] = {
        "H", "C", "L", "P"
    };

    for (int i = 0; i < 4; i++) {

        auto r = layout.navigationItem(i);

        Color bg = i == activeTab ? accent : sidebar;

        rectangle(scene, r, bg);

        regularFont.drawCentered(
            scene,
            layout.collapsed ? shortTabs[i] : tabs[i],
            r.x, r.y + 55, r.width,
            white, bg
        );
    }

    auto avatar = layout.avatar();

    rectangle(scene, avatar, accent);

    titleFont.drawCentered(
        scene, "P",
        avatar.x, avatar.y + 57,
        avatar.width, white, accent
    );

    if (!layout.collapsed) {

        auto r = layout.profileText();

        regularFont.draw(
            scene, "Игрок",
            r.x, r.y + 32, white, sidebar
        );

        smallFont.draw(
            scene, "Профиль",
            r.x, r.y + 65, muted, sidebar
        );
    }
}

void drawFooter(Scene2D& scene) {

    rectangle(scene, layout.footer(), sidebar);

    const char* buttons[] = {
        "X", "O", "L3", "L1/R1"
    };

    const char* labels[] = {
        "Выбрать", "Назад", "Меню", "Разделы"
    };

    Color colors[] = {
        blue, red, highlight, secondary
    };

    for (int i = 0; i < 4; i++) {

        auto r = layout.footerItem(i);

        int bw = i == 3 ? 110 : 66;

        Renderer::Rectangle button = {
            r.x, r.y + 28, bw, 48
        };

        rectangle(scene, button, colors[i]);

        smallFont.drawCentered(
            scene, buttons[i],
            button.x, button.y + 33,
            bw, background, colors[i]
        );

        smallFont.draw(
            scene, labels[i],
            r.x + bw + 16,
            r.y + 62,
            white, sidebar
        );
    }
}

void drawPageFooter(Scene2D& scene) {

    Renderer::Rectangle bar = {
        0, 972, 1920, 108
    };

    rectangle(scene, bar, sidebar);

    const char* buttons[] = {
        "X", "O", "D-pad"
    };

    const char* labels[] = {
        "Выбрать", "Назад", "Читать"
    };

    Color colors[] = {
        blue, red, secondary
    };

    int widths[] = {66, 66, 130};

    for (int i = 0; i < 3; i++) {

        int x = 80 + i * 360;

        Renderer::Rectangle button = {
            x, 1000, widths[i], 48
        };

        rectangle(scene, button, colors[i]);

        smallFont.drawCentered(
            scene, buttons[i],
            button.x, button.y + 33,
            widths[i], background, colors[i]
        );

        smallFont.draw(
            scene, labels[i],
            x + widths[i] + 16,
            1034, white, sidebar
        );
    }
}

void drawHeader(
    Scene2D& scene,
    const char* name
) {

    auto r = layout.header();

    titleFont.draw(
        scene, name,
        r.x, r.y + 53,
        white, background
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

        rectangle(scene, outline, highlight);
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
            white, card
        );
    }
}

void drawCatalog(Scene2D& scene) {

    drawHeader(scene, "Каталог");

    auto search = layout.searchBar();

    rectangle(scene, search, card);

    regularFont.draw(
        scene, "Поиск игр...",
        search.x + 24,
        search.y + 45,
        muted, card
    );

    if (database.visibleCount() == 0) {

        regularFont.draw(
            scene, "Каталог не загружен",
            layout.contentX(), 340,
            secondary, background
        );

        smallFont.draw(
            scene, database.error().c_str(),
            layout.contentX(), 390,
            muted, background
        );

        return;
    }

    int columns = layout.columns();
    int first = scrollRow * columns;
    int visible = columns * 2;

    for (int i = 0; i < visible; i++) {

        int index = first + i;

        const auto* game = database.get(index);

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

        Color bg = selected == i ? accent : card;

        rectangle(scene, r, bg);

        regularFont.drawCentered(
            scene, actions[i],
            r.x, r.y + 110,
            r.width, white, bg
        );
    }

    regularFont.draw(
        scene, "Рекомендуем тебе",
        layout.contentX(), 385,
        white, background
    );

    regularFont.draw(
        scene, "Недавно добавленные",
        layout.contentX(), 682,
        white, background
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

// ========================================
// ЛИЧНАЯ БИБЛИОТЕКА V0.5
// ========================================

void drawLibrary(Scene2D& scene) {

    drawHeader(scene, "Моя библиотека");

    int counts[6] = {
        static_cast<int>(libraryStore.entries.size()),
        libraryStore.countByStatus(Lib::Status::Planned),
        libraryStore.countByStatus(Lib::Status::Playing),
        libraryStore.countByStatus(Lib::Status::Completed),
        libraryStore.countByStatus(Lib::Status::Dropped),
        libraryStore.countFavorites()
    };

    int width = (layout.contentWidth() - 75) / 6;

    // Категории библиотеки.
    for (int i = 0; i < 6; i++) {

        Renderer::Rectangle r = {
            layout.contentX() + i * (width + 15),
            120, width, 65
        };

        bool active = i == libraryView.filter;

        Color bg = active ? accent : card;

        if (active && !libraryView.gridFocused) {

            Renderer::Rectangle outline = {
                r.x - 3,
                r.y - 3,
                r.width + 6,
                r.height + 6
            };

            rectangle(scene, outline, highlight);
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
            scene, label,
            r.x, r.y + 43,
            r.width,
            white, bg
        );
    }

    char info[128];

    std::snprintf(
        info,
        sizeof(info),
        "%s: %d",
        LibraryView::filterName(libraryView.filter),
        libraryView.count()
    );

    smallFont.draw(
        scene, info,
        layout.contentX(), 220,
        secondary, background
    );

    // Пустая категория.
    if (libraryView.count() == 0) {

        regularFont.drawCentered(
            scene,
            "В этой категории пока нет игр",
            layout.contentX(),
            470,
            layout.contentWidth(),
            white, background
        );

        smallFont.drawCentered(
            scene,
            "Добавь игру через каталог",
            layout.contentX(),
            520,
            layout.contentWidth(),
            muted, background
        );

        return;
    }

    int columns = layout.columns();

    int first =
        libraryView.scrollRow * columns;

    int visible = columns * 2;

    // Карточки сохранённых игр.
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

        // Нижняя плашка с названием и статусом.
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
            white, card,
            label.width - 16
        );

        const char* status =
            LibraryView::statusName(entry.status);

        if (entry.status == 0)
            status = "Избранное";

        smallFont.draw(
            scene,
            status,
            label.x + 8,
            label.y + 54,
            highlight, card,
            label.width - 16
        );

        // Отметка избранного.
        if (entry.favorite) {

            Renderer::Rectangle favorite = {
                r.x + r.width - 42,
                r.y + 8,
                34, 34
            };

            rectangle(scene, favorite, accent);

            smallFont.drawCentered(
                scene,
                "+",
                favorite.x,
                favorite.y + 25,
                favorite.width,
                white, accent
            );
        }
    }

    // Индикатор позиции в библиотеке.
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
// ПРОФИЛЬ
// ========================================

void drawProfile(Scene2D& scene) {

    drawHeader(scene, "Профиль");

    int x = layout.contentX();

    Renderer::Rectangle profile = {
        x, 130, layout.contentWidth(), 200
    };

    rectangle(scene, profile, card);

    titleFont.draw(
        scene, "Игрок",
        x + 40, 210,
        white, card
    );

    regularFont.draw(
        scene, "Настройки",
        x + 40, 280,
        highlight, card
    );

    regularFont.draw(
        scene, "Статистика",
        x, 410,
        white, background
    );

    int planned =
        libraryStore.countByStatus(Lib::Status::Planned);

    int playing =
        libraryStore.countByStatus(Lib::Status::Playing);

    int completed =
        libraryStore.countByStatus(Lib::Status::Completed);

    int dropped =
        libraryStore.countByStatus(Lib::Status::Dropped);

    int favorites =
        libraryStore.countFavorites();

    char s1[64], s2[64], s3[64], s4[64], s5[64];

    std::snprintf(
        s1, sizeof(s1),
        "В планах: %d", planned
    );

    std::snprintf(
        s2, sizeof(s2),
        "Играю: %d", playing
    );

    std::snprintf(
        s3, sizeof(s3),
        "Пройдено: %d", completed
    );

    std::snprintf(
        s4, sizeof(s4),
        "Брошено: %d", dropped
    );

    std::snprintf(
        s5, sizeof(s5),
        "Избранное: %d", favorites
    );

    const char* stats[] = {
        s1, s2, s3, s4, s5
    };

    int width =
        (layout.contentWidth() - 80) / 5;

    for (int i = 0; i < 5; i++) {

        Renderer::Rectangle r = {
            x + i * (width + 20),
            440, width, 130
        };

        rectangle(scene, r, card);

        smallFont.drawCentered(
            scene, stats[i],
            r.x, r.y + 78,
            r.width, white, card
        );
    }

    regularFont.draw(
        scene, "Любимые жанры",
        x, 640, white, background
    );

    smallFont.draw(
        scene, "Пока нет данных",
        x, 685, muted, background
    );

    regularFont.draw(
        scene, "Достижения",
        x, 780, white, background
    );

    regularFont.draw(
        scene, "Активность",
        x, 890, white, background
    );
}
