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

void drawGamePage(Scene2D& scene) {

    logStep("PAGE 1: find game");

    const Catalog::Game* game = database.findById(page.gameId);

    if (!game)
        return;

    Lib::Entry entry = libraryStore.get(game->id);

    logStep("PAGE 2: cover");

    Renderer::Rectangle coverRect = {80, 80, 300, 450};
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

    logStep("PAGE 3: background image");

    Renderer::Rectangle imageRect = {1100, 80, 740, 416};
    rectangle(scene, imageRect, card);

    imageCache.draw(scene, assetRoot + game->image, imageRect);

    logStep("PAGE 4: title");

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

    logStep("PAGE 5: buttons");

    Renderer::Rectangle statusButton = {430, 310, 315, 64};
    Renderer::Rectangle favoriteButton = {765, 310, 315, 64};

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

    logStep("PAGE 6: description");

    Renderer::Rectangle panel = {80, 560, 1760, 380};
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

        if (page.descLine + GamePage::VISIBLE_LINES <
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

    logStep("PAGE 7: complete");
}

void drawInterface(Scene2D& scene) {

    logStep("DI 1: before framebuffer fill");

    scene.FrameBufferFill(background);

    logStep("DI 2: after framebuffer fill");

    if (page.open) {

        logStep("DI PAGE: before");
        drawGamePage(scene);
        logStep("DI PAGE: after");

        drawPageFooter(scene);

        logStep("DI PAGE: footer complete");
        return;
    }

    logStep("DI 3: before sidebar");

    drawSidebar(scene);

    logStep("DI 4: after sidebar");

    logStep("DI 5: before content");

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

    logStep("DI 6: after content");

    drawFooter(scene);

    logStep("DI 7: after footer");
}
