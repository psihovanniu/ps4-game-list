
#include <cstdio>
#include <cstdint>

#include "graphics.h"
#include "controller.h"
#include "renderer.hpp"
#include "text.hpp"

#include <orbis/UserService.h>

Renderer::Layout layout;

Text::Font titleFont;
Text::Font regularFont;
Text::Font smallFont;

int activeTab = 0;
int selected = 0;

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

    rectangle(scene, layout.sidebar(), sidebar);

    if (!layout.collapsed) {

        titleFont.draw(
            scene,
            "PS4 LIBRARY",
            45, 87,
            highlight, sidebar,
            layout.sidebarWidth() - 90
        );

    } else {

        titleFont.drawCentered(
            scene, "PS",
            0, 87,
            layout.sidebarWidth(),
            highlight, sidebar
        );
    }

    const char* icons[] = {
        "H", "C", "L", "P"
    };

    for (int i = 0; i < 4; i++) {

        auto r = layout.navigationItem(i);

        Color bg =
            i == activeTab ? accent : sidebar;

        rectangle(scene, r, bg);

        if (layout.collapsed) {

            regularFont.drawCentered(
                scene, icons[i],
                r.x, r.y + 55,
                r.width,
                white, bg
            );

        } else {

            regularFont.draw(
                scene, tabs[i],
                r.x + 36,
                r.y + 55,
                i == activeTab ? white : secondary,
                bg,
                r.width - 72,
                r.y,
                r.y + r.height
            );
        }
    }

    scene.DrawRectangle(
        36, 900,
        layout.sidebarWidth() - 72,
        2, border
    );

    auto avatar = layout.avatar();

    rectangle(scene, avatar, accent);

    titleFont.drawCentered(
        scene, "P",
        avatar.x,
        avatar.y + 54,
        avatar.width,
        white, accent
    );

    if (!layout.collapsed) {

        auto p = layout.profileText();

        regularFont.draw(
            scene, "Игрок",
            p.x, p.y + 32,
            white, sidebar,
            p.width
        );

        smallFont.draw(
            scene, "Профиль",
            p.x, p.y + 65,
            muted, sidebar,
            p.width
        );
    }
}

void drawFooter(Scene2D& scene) {

    rectangle(scene, layout.footer(), sidebar);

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

        int buttonWidth = i == 3 ? 110 : 66;

        scene.DrawRectangle(
            r.x,
            r.y + 28,
            buttonWidth,
            52,
            card
        );

        smallFont.drawCentered(
            scene,
            buttons[i],
            r.x,
            r.y + 63,
            buttonWidth,
            colors[i],
            card
        );

        smallFont.draw(
            scene,
            labels[i],
            r.x + buttonWidth + 21,
            r.y + 63,
            white,
            sidebar,
            r.width - buttonWidth - 30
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
        r.y + 54,
        white,
        background,
        r.width
    );
}

void drawCover(
    Scene2D& scene,
    Renderer::Rectangle r,
    bool focused
) {

    if (focused) {

        scene.DrawRectangle(
            r.x - 5,
            r.y - 5,
            r.width + 10,
            r.height + 10,
            highlight
        );
    }

    rectangle(scene, r, card);

    smallFont.drawCentered(
        scene,
        "Обложка",
        r.x,
        r.y + r.height / 2 + 10,
        r.width,
        muted,
        card
    );
}

void drawCatalog(Scene2D& scene) {

    drawHeader(scene, "Каталог игр");

    auto search = layout.searchBar();

    rectangle(scene, search, card);

    regularFont.draw(
        scene,
        "Поиск игр...",
        search.x + 36,
        search.y + 46,
        muted,
        card,
        search.width - 72
    );

    int count = layout.columns() * 2;

    for (int i = 0; i < count; i++) {

        drawCover(
            scene,
            layout.cover(i),
            i == selected
        );
    }
}

void drawHome(Scene2D& scene) {

    drawHeader(scene, "Главная");

    const char* names[] = {
        "Во что играть?",
        "Рекомендации дня"
    };

    const char* descriptions[] = {
        "Случайная игра из твоих планов",
        "Новая подборка каждый день"
    };

    for (int i = 0; i < 2; i++) {

        auto r = layout.homeAction(i);

        Color bg =
            selected == i ? accent : card;

        rectangle(scene, r, bg);

        titleFont.draw(
            scene,
            names[i],
            r.x + 36,
            r.y + 76,
            white,
            bg,
            r.width - 72
        );

        smallFont.draw(
            scene,
            descriptions[i],
            r.x + 36,
            r.y + 128,
            secondary,
            bg,
            r.width - 72
        );
    }

    const char* sections[] = {
        "Рекомендуем тебе",
        "Недавно добавленные"
    };

    for (int section = 0; section < 2; section++) {

        regularFont.draw(
            scene,
            sections[section],
            layout.contentX(),
            381 + section * 297,
            white,
            background,
            layout.contentWidth()
        );

        for (int i = 0; i < 8; i++) {

            drawCover(
                scene,
                layout.homeCover(section, i),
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

    int gap = 18;

    int width =
        (layout.contentWidth() - gap * 5) / 6;

    for (int i = 0; i < 6; i++) {

        int x =
            layout.contentX() + i * (width + gap);

        Color bg = i == 0 ? accent : card;

        scene.DrawRectangle(
            x, 129, width, 69, bg
        );

        smallFont.drawCentered(
            scene,
            filters[i],
            x, 173, width,
            white, bg
        );
    }

    for (int i = 0; i < layout.columns() * 2; i++) {

        drawCover(
            scene,
            layout.cover(i),
            selected == i
        );
    }
}

void drawProfile(Scene2D& scene) {

    drawHeader(scene, "Профиль");

    int x = layout.contentX();
    int w = layout.contentWidth();

    scene.DrawRectangle(
        x, 129, w, 228, card
    );

    scene.DrawRectangle(
        x + 36, 165, 156, 156, accent
    );

    titleFont.drawCentered(
        scene, "P",
        x + 36, 260, 156,
        white, accent
    );

    titleFont.draw(
        scene, "Игрок",
        x + 228, 221,
        white, card,
        w - 500
    );

    smallFont.draw(
        scene,
        "Редактировать профиль",
        x + 228, 273,
        secondary, card,
        w - 500
    );

    scene.DrawRectangle(
        x + w - 285,
        198, 249, 78, accent
    );

    regularFont.drawCentered(
        scene,
        "Настройки",
        x + w - 285,
        248, 249,
        white, accent
    );

    const char* stats[] = {
        "В библиотеке",
        "Пройдено",
        "Играю",
        "Избранное"
    };

    int statWidth = (w - 63) / 4;

    for (int i = 0; i < 4; i++) {

        int sx = x + i * (statWidth + 21);

        scene.DrawRectangle(
            sx, 387,
            statWidth, 171, card
        );

        titleFont.draw(
            scene, "0",
            sx + 30, 462,
            highlight, card,
            statWidth - 60
        );

        smallFont.draw(
            scene, stats[i],
            sx + 30, 522,
            secondary, card,
            statWidth - 60
        );
    }

    int half = (w - 30) / 2;

    scene.DrawRectangle(
        x, 591, half, 345, card
    );

    regularFont.draw(
        scene,
        "Любимые жанры",
        x + 36, 648,
        white, card,
        half - 72
    );

    smallFont.draw(
        scene,
        "Пока нет данных",
        x + 36, 714,
        muted, card,
        half - 72
    );

    int right = x + half + 30;

    scene.DrawRectangle(
        right, 591, half, 165, card
    );

    regularFont.draw(
        scene,
        "Достижения",
        right + 36, 648,
        white, card,
        half - 72
    );

    scene.DrawRectangle(
        right, 786, half, 150, card
    );

    regularFont.draw(
        scene,
        "История активности",
        right + 36, 843,
        white, card,
        half - 72
    );
}

void drawInterface(Scene2D& scene) {

    scene.FrameBufferFill(background);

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

int main() {

    Scene2D scene(1920, 1080, 4);

    if (!scene.Init(64 * 1024 * 1024, 2)) {

        printf("Graphics initialization failed\n");
        return 1;
    }

    if (!titleFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-SemiBold.ttf",
        48
    )) {
        printf("Title font failed\n");
        return 1;
    }

    if (!regularFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        32
    )) {
        printf("Regular font failed\n");
        return 1;
    }

    if (!smallFont.load(
        scene,
        "/app0/assets/fonts/Montserrat-Regular.ttf",
        26
    )) {
        printf("Small font failed\n");
        return 1;
    }

    int userId = 0;

    sceUserServiceInitialize(nullptr);
    sceUserServiceGetInitialUser(&userId);

    Controller controller;

    if (!controller.Init(userId)) {

        printf("Controller initialization failed\n");
        return 1;
    }

    int frame = 0;

    while (true) {

        if (controller.L3Pressed()) {

            layout.toggleSidebar();
            selected = 0;
        }

        if (controller.L1Pressed()) {

            activeTab = (activeTab + 3) % 4;
            selected = 0;
        }

        if (controller.R1Pressed()) {

            activeTab = (activeTab + 1) % 4;
            selected = 0;
        }

        int columns =
            activeTab == 0 ? 8 : layout.columns();

        if (controller.DpadLeftPressed())
            selected--;

        if (controller.DpadRightPressed())
            selected++;

        if (controller.DpadUpPressed())
            selected -= columns;

        if (controller.DpadDownPressed())
            selected += columns;

        int maximum =
            activeTab == 0
            ? 17
            : layout.columns() * 2 - 1;

        if (activeTab == 3)
            maximum = 0;

        if (selected < 0)
            selected = 0;

        if (selected > maximum)
            selected = maximum;

        drawInterface(scene);

        scene.SubmitFlip(frame);
        scene.FrameWait(frame);
        scene.FrameBufferSwap();

        frame++;
    }

    return 0;
}
