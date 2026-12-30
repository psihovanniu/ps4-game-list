#pragma once
#include "locales.hpp"

#include <string>
#include <algorithm>

#include "design.hpp"
#include "navigation.hpp"
#include "library.hpp"
#include "views_home_v1.hpp"

namespace SettingsV1 {

    enum Action {

        Theme = 0,
        Language,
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
            ? Locale::get(Locale::Key::On)
            : Locale::get(Locale::Key::Off);
    }

    inline const char* animationValue(
        const Lib::Store& library
    ) {

        if (!library.settings.animations)
            return Locale::get(Locale::Key::Off);

        if (library.settings.performanceMode)
            return Locale::get(Locale::Key::Paused);

        return Locale::get(Locale::Key::On);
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
            Locale::get(Locale::Key::Confirm_action);

        const char* description =
            Locale::get(Locale::Key::Check_your_selection);

        if (state.confirmation == RestoreBackup) {

            title = Locale::get(Locale::Key::Restore_data);

            description =
                Locale::get(Locale::Key::The_backup_will_replace_current_progress);

        } else if (
            state.confirmation == ImportData
        ) {

            title = Locale::get(Locale::Key::Import_save);

            description =
                Locale::get(Locale::Key::Current_data_may_be_replaced);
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
            Locale::get(Locale::Key::X_Confirm),
            true,
            theme
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::O_Cancel),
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
            Locale::get(Locale::Key::Settings),
            x, 85,
            theme.text,
            theme.background,
            w
        );

        drawSection(
            scene,
            Locale::get(Locale::Key::APPEARANCE),
            x, 125, w,
            theme
        );

        drawThemePreview(
            scene,
            {x, 140, w, 70},
            design.theme
        );

        const std::string labels[ActionCount] = {

            Locale::get(Locale::Key::Color_theme),
            Locale::get(Locale::Key::Language),
            Locale::get(Locale::Key::Smooth_animations),
            Locale::get(Locale::Key::Performance_mode),
            Locale::get(Locale::Key::Automatic_backups),
            Locale::get(Locale::Key::Create_backup_263),
            Locale::get(Locale::Key::Restore_save),
            Locale::get(Locale::Key::Export_data),
            Locale::get(Locale::Key::Import_data),
            Locale::get(Locale::Key::About)
        };

        const std::string values[ActionCount] = {

            theme.name,
            std::string("<  ") + Locale::name() + "  >",

            animationValue(library),

            toggle(
                library.settings.performanceMode
            ),

            toggle(
                library.settings.autoBackup
            ),

            Locale::get(Locale::Key::Create),
            Locale::get(Locale::Key::Choose_backup),
            Locale::get(Locale::Key::Export),
            Locale::get(Locale::Key::Import),
            "PS4 Library 1.13"
        };

        const int positions[ActionCount] = {

            222,
            281,
            340,
            432, 495, 558, 621, 684, 747,
            855
        };

        drawSection(
            scene,
            Locale::get(Locale::Key::SYSTEM_AND_SAVES),
            x, 415, w,
            theme
        );

        drawSection(
            scene,
            Locale::get(Locale::Key::INFORMATION),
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
            Locale::get(Locale::Key::X_Select_D_pad_Navigate_L1_R1_Tabs),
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
