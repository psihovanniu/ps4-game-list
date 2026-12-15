#pragma once

#include <string>
#include <algorithm>

#include "design.hpp"
#include "navigation.hpp"
#include "library.hpp"
#include "views_home_v1.hpp"

namespace SettingsV1 {

    enum Action {

        Theme = 0,
        Animations,
        Performance,
        AutoBackup,
        CreateBackup,
        RestoreBackup,
        ExportData,
        ImportData,
        About,

        ActionCount
    };

    struct State {

        int selected = 0;

        int confirmation = -1;

        std::string message;

        void move(int delta) {

            selected = std::clamp(
                selected + delta,
                0,
                static_cast<int>(ActionCount) - 1
            );
        }

        void confirm(int action) {

            confirmation = action;
        }

        void cancel() {

            confirmation = -1;
        }
    };

    inline const char* toggle(bool value) {

        return value
            ? "Включено"
            : "Выключено";
    }

    inline const char* animationValue(
        const Lib::Store& library
    ) {

        if (!library.settings.animations)
            return "Выключено";

        if (library.settings.performanceMode)
            return "Приостановлено";

        return "Включено";
    }

    inline void drawRow(
        Scene2D& scene,
        Renderer::Rectangle r,
        const std::string& label,
        const std::string& value,
        bool focused,
        const Design::Theme& theme
    ) {

        if (focused) {

            rectangle(
                scene,
                Design::expand(r, 2),
                theme.highlight
            );
        }

        Color bg = focused
            ? theme.accent
            : theme.card;

        rectangle(scene, r, bg);

        int labelWidth = r.width * 58 / 100;

        smallFont.draw(
            scene,
            label.c_str(),
            r.x + 22,
            r.y + 42,
            theme.text,
            bg,
            labelWidth - 40
        );

        smallFont.draw(
            scene,
            value.c_str(),
            r.x + labelWidth,
            r.y + 42,
            focused
                ? theme.text
                : theme.highlight,
            bg,
            r.width - labelWidth - 20
        );
    }

    inline void drawSection(
        Scene2D& scene,
        const char* title,
        int x,
        int y,
        int width,
        const Design::Theme& theme
    ) {

        smallFont.draw(
            scene,
            title,
            x,
            y,
            theme.secondary,
            theme.background,
            width
        );
    }

    inline void drawThemePreview(
        Scene2D& scene,
        Renderer::Rectangle r,
        int selectedTheme
    ) {

        int gap = 12;

        int width =
            (r.width -
             gap * (Design::THEME_COUNT - 1))
            / Design::THEME_COUNT;

        for (int i = 0;
             i < Design::THEME_COUNT;
             i++) {

            const auto& theme =
                Design::getTheme(i);

            Renderer::Rectangle preview = {

                r.x + i * (width + gap),
                r.y,
                width,
                r.height
            };

            if (i == selectedTheme) {

                rectangle(
                    scene,
                    Design::expand(preview, 3),
                    theme.highlight
                );
            }

            rectangle(
                scene,
                preview,
                theme.background
            );

            rectangle(
                scene,
                {
                    preview.x + 8,
                    preview.y + 8,
                    width - 16,
                    22
                },
                theme.accent
            );

            rectangle(
                scene,
                {
                    preview.x + 8,
                    preview.y + 38,
                    (width - 24) / 2,
                    30
                },
                theme.card
            );

            rectangle(
                scene,
                {
                    preview.x + width / 2 + 4,
                    preview.y + 38,
                    (width - 24) / 2,
                    30
                },
                theme.highlight
            );
        }
    }

    inline void drawConfirmation(
        Scene2D& scene,
        const State& state,
        const Design::Theme& theme
    ) {

        Renderer::Rectangle panel = {
            410, 300, 1100, 480
        };

        rectangle(
            scene,
            Design::expand(panel, 4),
            theme.border
        );

        rectangle(
            scene,
            panel,
            theme.sidebar
        );

        const char* title =
            "Подтвердить действие?";

        const char* description =
            "Проверь выбранное действие";

        if (state.confirmation == RestoreBackup) {

            title = "Восстановить данные?";

            description =
                "Текущий прогресс будет заменён копией";

        } else if (
            state.confirmation == ImportData
        ) {

            title = "Импортировать сохранение?";

            description =
                "Текущие данные могут быть заменены";
        }

        titleFont.drawCentered(
            scene,
            title,
            panel.x,
            panel.y + 95,
            panel.width,
            theme.text,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            description,
            panel.x,
            panel.y + 185,
            panel.width,
            theme.secondary,
            theme.sidebar
        );

        HomeV1::drawButton(
            scene,
            {
                panel.x + 40,
                panel.y + 300,
                panel.width - 80,
                65
            },
            "X: подтвердить",
            true,
            theme
        );

        smallFont.drawCentered(
            scene,
            "O: отменить",
            panel.x,
            panel.y + 425,
            panel.width,
            theme.muted,
            theme.sidebar
        );
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Lib::Store& library,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme = design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            "Настройки",
            x, 85,
            theme.text,
            theme.background,
            w
        );

        drawSection(
            scene,
            "ОФОРМЛЕНИЕ",
            x, 125, w,
            theme
        );

        drawThemePreview(
            scene,
            {x, 145, w, 80},
            design.theme
        );

        const std::string labels[ActionCount] = {

            "Цветовая тема",
            "Плавные анимации",
            "Экономный режим",
            "Автоматические копии",
            "Создать резервную копию",
            "Восстановить сохранение",
            "Экспортировать данные",
            "Импортировать данные",
            "О приложении"
        };

        const std::string values[ActionCount] = {

            theme.name,

            animationValue(library),

            toggle(
                library.settings.performanceMode
            ),

            toggle(
                library.settings.autoBackup
            ),

            "Создать",
            "Выбрать копию",
            "Экспорт",
            "Импорт",
            "PS4 Library 1.1"
        };

        const int positions[ActionCount] = {

            245,
            310,
            420,
            485,
            550,
            615,
            680,
            745,
            855
        };

        drawSection(
            scene,
            "СИСТЕМА И СОХРАНЕНИЯ",
            x, 400, w,
            theme
        );

        drawSection(
            scene,
            "ИНФОРМАЦИЯ",
            x, 835, w,
            theme
        );

        for (int i = 0;
             i < ActionCount;
             i++) {

            drawRow(
                scene,
                {
                    x,
                    positions[i],
                    w,
                    57
                },
                labels[i],
                values[i],
                state.selected == i,
                theme
            );
        }

        if (!state.message.empty()) {

            smallFont.draw(
                scene,
                state.message.c_str(),
                x, 960,
                theme.highlight,
                theme.background,
                w
            );
        }

        rectangle(
            scene,
            layout.footer(),
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            "X: выбрать | Стрелки: навигация | L1/R1: разделы",
            layout.sidebarWidth(),
            1050,
            1920 - layout.sidebarWidth(),
            theme.text,
            theme.sidebar
        );

        if (state.confirmation >= 0) {

            drawConfirmation(
                scene,
                state,
                theme
            );
        }
    }
}
