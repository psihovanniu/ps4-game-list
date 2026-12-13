#pragma once

std::string joinList(
    const std::vector<std::string>& items
) {

    std::string result;

    for (size_t i = 0; i < items.size(); i++) {

        if (i > 0)
            result += ", ";

        result += items[i];
    }

    return result;
}

void drawGameTitle(
    Scene2D& scene,
    const std::string& name
) {

    auto lines = GamePage::wrapText(
        titleFont, name, 640
    );

    for (size_t i = 0;
         i < lines.size() && i < 2;
         i++) {

        std::string line = lines[i];

        if (i == 1 && lines.size() > 2)
            line += "...";

        titleFont.draw(
            scene,
            line.c_str(),
            430,
            130 + static_cast<int>(i) * 55,
            white,
            background,
            640
        );
    }
}

void drawGameButton(
    Scene2D& scene,
    Renderer::Rectangle r,
    const char* label,
    int index
) {

    bool focused = page.focus == index;

    Color bg = focused ? accent : card;

    if (focused) {

        Renderer::Rectangle outline = {
            r.x - 3,
            r.y - 3,
            r.width + 6,
            r.height + 6
        };

        rectangle(scene, outline, highlight);
    }

    rectangle(scene, r, bg);

    smallFont.drawCentered(
        scene,
        label,
        r.x + 5,
        r.y + 38,
        r.width - 10,
        white,
        bg
    );
}

void drawGamePage(Scene2D& scene) {

    const Catalog::Game* game =
        database.findById(page.gameId);

    if (!game)
        return;

    Lib::Entry entry =
        libraryStore.get(game->id);

    // Обложка.
    Renderer::Rectangle coverRect = {
        80, 80, 300, 450
    };

    rectangle(scene, coverRect, card);

    if (!imageCache.draw(
        scene,
        assetRoot + game->cover,
        coverRect
    )) {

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

    // Фоновое изображение.
    Renderer::Rectangle imageRect = {
        1100, 80, 740, 416
    };

    rectangle(scene, imageRect, card);

    imageCache.draw(
        scene,
        assetRoot + game->image,
        imageRect
    );

    drawGameTitle(scene, game->name);

    // Год и рейтинг RAWG.
    std::string meta;

    if (game->year > 0)
        meta += std::to_string(game->year);

    if (game->rating > 0.0f) {

        char rating[64];

        std::snprintf(
            rating,
            sizeof(rating),
            "RAWG: %.1f / 5",
            static_cast<double>(game->rating)
        );

        if (!meta.empty())
            meta += "  |  ";

        meta += rating;
    }

    regularFont.draw(
        scene,
        meta.c_str(),
        430, 235,
        secondary,
        background,
        640
    );

    // Жанры.
    std::string genres =
        joinList(game->genres);

    smallFont.draw(
        scene,
        genres.c_str(),
        430, 280,
        muted,
        background,
        640
    );

    // Первый ряд кнопок.
    Renderer::Rectangle statusButton = {
        430, 310, 315, 58
    };

    Renderer::Rectangle favoriteButton = {
        765, 310, 315, 58
    };

    // Второй ряд кнопок.
    Renderer::Rectangle ratingButton = {
        430, 385, 315, 58
    };

    Renderer::Rectangle notesButton = {
        765, 385, 315, 58
    };

    std::string statusText =
        entry.status == 0
        ? "Добавить в список"
        : std::string("Статус: ") +
            GamePage::statusLabel(entry.status);

    drawGameButton(
        scene,
        statusButton,
        statusText.c_str(),
        0
    );

    drawGameButton(
        scene,
        favoriteButton,
        entry.favorite
            ? "В избранном"
            : "В избранное",
        1
    );

    char personalRating[64];

    if (entry.rating > 0) {

        std::snprintf(
            personalRating,
            sizeof(personalRating),
            "Моя оценка: %d/10",
            entry.rating
        );

    } else {

        std::snprintf(
            personalRating,
            sizeof(personalRating),
            "Оценить игру"
        );
    }

    drawGameButton(
        scene,
        ratingButton,
        personalRating,
        2
    );

    drawGameButton(
        scene,
        notesButton,
        entry.notes.empty()
            ? "Добавить заметку"
            : "Изменить заметку",
        3
    );

    // Подсказка управления.
    if (saveFailed) {

        smallFont.draw(
            scene,
            "Ошибка сохранения",
            430, 485,
            red,
            background,
            640
        );

    } else {

        smallFont.draw(
            scene,
            "X: выбрать | O: назад",
            430, 485,
            muted,
            background,
            640
        );
    }

    // Описание игры.
    Renderer::Rectangle panel = {
        80, 560, 1760, 380
    };

    rectangle(scene, panel, card);

    if (page.lines.empty()) {

        smallFont.draw(
            scene,
            "Описание отсутствует",
            110, 612,
            muted,
            card
        );

    } else {

        for (int i = 0;
             i < GamePage::VISIBLE_LINES;
             i++) {

            size_t index =
                static_cast<size_t>(
                    page.descLine + i
                );

            if (index >= page.lines.size())
                break;

            smallFont.draw(
                scene,
                page.lines[index].c_str(),
                110,
                612 + i * 40,
                white,
                card,
                1700,
                560,
                940
            );
        }

        if (page.descLine +
            GamePage::VISIBLE_LINES <
            static_cast<int>(
                page.lines.size()
            )) {

            smallFont.draw(
                scene,
                "Ещё...",
                1710, 925,
                muted,
                card,
                100
            );
        }
    }

    // Предпросмотр личной заметки.
    if (!entry.notes.empty()) {

        Renderer::Rectangle notePanel = {
            1100, 505, 740, 42
        };

        rectangle(
            scene,
            notePanel,
            sidebar
        );

        std::string preview =
            "Заметка: " + entry.notes;

        smallFont.draw(
            scene,
            preview.c_str(),
            notePanel.x + 10,
            notePanel.y + 29,
            highlight,
            sidebar,
            notePanel.width - 20
        );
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
