#pragma once

std::string joinList(const std::vector<std::string>& items) {

    std::string result;

    for (size_t i = 0; i < items.size(); i++) {

        if (i > 0)
            result += ", ";

        result += items[i];
    }

    return result;
}

// Перенос длинного названия с поддержкой UTF-8.
void drawGameTitle(
    Scene2D& scene,
    const std::string& name
) {

    const int maxWidth = 640;

    if (titleFont.measure(name.c_str()) <= maxWidth) {

        titleFont.draw(
            scene, name.c_str(),
            430, 135,
            white, background,
            maxWidth
        );

        return;
    }

    size_t split = 0;
    size_t lastSpace = std::string::npos;

    const char* begin = name.c_str();
    const char* p = begin;

    while (*p) {

        size_t previous =
            static_cast<size_t>(p - begin);

        Text::nextChar(p);

        size_t current =
            static_cast<size_t>(p - begin);

        std::string part = name.substr(0, current);

        if (titleFont.measure(part.c_str()) > maxWidth)
            break;

        split = current;

        if (name[previous] == ' ')
            lastSpace = previous;
    }

    if (lastSpace != std::string::npos &&
        lastSpace > 0) {

        split = lastSpace;
    }

    if (split == 0) {

        titleFont.draw(
            scene, name.c_str(),
            430, 135,
            white, background,
            maxWidth
        );

        return;
    }

    std::string first = name.substr(0, split);
    std::string second = name.substr(split);

    while (!second.empty() && second[0] == ' ')
        second.erase(0, 1);

    titleFont.draw(
        scene, first.c_str(),
        430, 135,
        white, background,
        maxWidth
    );

    titleFont.draw(
        scene, second.c_str(),
        430, 190,
        white, background,
        maxWidth
    );
}

void drawGamePage(Scene2D& scene) {

    const Catalog::Game* game =
        database.findById(page.gameId);

    if (!game)
        return;

    Lib::Entry entry = libraryStore.get(game->id);

    // Обложка игры.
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
            white, card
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

    // Название игры.
    drawGameTitle(scene, game->name);

    // Год и рейтинг.
    std::string meta;

    if (game->year > 0)
        meta += std::to_string(game->year);

    if (game->rating > 0.0f) {

        char rating[64];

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
            430, 245,
            secondary, background,
            640
        );
    }

    // Жанры.
    std::string genres = joinList(game->genres);

    if (!genres.empty()) {

        smallFont.draw(
            scene,
            genres.c_str(),
            430, 290,
            muted, background,
            640
        );
    }

    // Статус и избранное.
    Renderer::Rectangle statusButton = {
        430, 335, 315, 64
    };

    Renderer::Rectangle favoriteButton = {
        765, 335, 315, 64
    };

    Color statusColor =
        page.focus == 0 ? accent : card;

    Color favoriteColor =
        page.focus == 1 ? accent : card;

    rectangle(scene, statusButton, statusColor);
    rectangle(scene, favoriteButton, favoriteColor);

    std::string statusText =
        entry.status == 0
        ? std::string("Добавить в список")
        : std::string("Статус: ") +
            GamePage::statusLabel(entry.status);

    smallFont.drawCentered(
        scene,
        statusText.c_str(),
        statusButton.x,
        statusButton.y + 42,
        statusButton.width,
        white, statusColor
    );

    smallFont.drawCentered(
        scene,
        entry.favorite
            ? "В избранном"
            : "В избранное",
        favoriteButton.x,
        favoriteButton.y + 42,
        favoriteButton.width,
        white, favoriteColor
    );

    if (saveFailed) {

        smallFont.draw(
            scene,
            "Не удалось сохранить библиотеку",
            430, 445,
            red, background,
            650
        );
    }

    smallFont.draw(
        scene,
        "Данные: RAWG",
        430, 490,
        muted, background,
        640
    );

    // Панель описания.
    Renderer::Rectangle panel = {
        80, 560, 1760, 380
    };

    rectangle(scene, panel, card);

    if (page.lines.empty()) {

        smallFont.draw(
            scene,
            "Описание отсутствует",
            110, 612,
            muted, card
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
                110, 612 + i * 40,
                white, card,
                1700,
                560, 940
            );
        }

        if (page.descLine +
            GamePage::VISIBLE_LINES <
            static_cast<int>(page.lines.size())) {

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
