
#include <cstdio>
#include <cstdint>

#include "graphics.h"
#include "controller.h"
#include "renderer.hpp"

#include <orbis/UserService.h>

Renderer::Layout layout;

int activeTab = 1;
int selected = 0;

Color background = {16, 16, 24};
Color sidebar = {24, 24, 34};
Color card = {34, 34, 48};
Color accent = {139, 92, 246};
Color secondary = {75, 75, 95};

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

void drawInterface(Scene2D& scene) {

    scene.FrameBufferFill(background);

    rectangle(scene, layout.sidebar(), sidebar);

    for (int i = 0; i < 4; i++) {

        auto item = layout.navigationItem(i);

        rectangle(
            scene,
            item,
            i == activeTab ? accent : card
        );

        scene.DrawRectangle(
            item.x + 22,
            item.y + 22,
            28, 28,
            secondary
        );
    }

    rectangle(scene, layout.searchBar(), card);

    int visible = layout.columns() * 2;

    for (int i = 0; i < visible; i++) {

        auto r = layout.cover(i);

        if (i == selected) {
            scene.DrawRectangle(
                r.x - 5,
                r.y - 5,
                r.width + 10,
                r.height + 10,
                accent
            );
        }

        rectangle(scene, r, card);

        scene.DrawRectangle(
            r.x + 20,
            r.y + r.height - 65,
            r.width - 40,
            12,
            secondary
        );
    }

    rectangle(scene, layout.avatar(), accent);
    rectangle(scene, layout.footer(), sidebar);
}

int main() {

    Scene2D scene(1920, 1080, 4);

    if (!scene.Init(64 * 1024 * 1024, 2)) {
        printf("Graphics initialization failed\n");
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
        }

        if (controller.R1Pressed()) {
            activeTab = (activeTab + 1) % 4;
        }

        if (controller.DpadLeftPressed()) {
            selected--;
        }

        if (controller.DpadRightPressed()) {
            selected++;
        }

        if (controller.DpadUpPressed()) {
            selected -= layout.columns();
        }

        if (controller.DpadDownPressed()) {
            selected += layout.columns();
        }

        int maximum = layout.columns() * 2 - 1;

        if (selected < 0) selected = 0;
        if (selected > maximum) selected = maximum;

        drawInterface(scene);

        scene.SubmitFlip(frame);
        scene.FrameWait(frame);
        scene.FrameBufferSwap();

        frame++;
    }

    return 0;
}
