#pragma once

#include "recommendations.hpp"

namespace ProfileView {

    struct State {

        int section = 0;
        int selected = 0;

        bool confirmRestore = false;

        std::string message;
    };

    inline const char* yesNo(bool value) {

        return value ? "Вкл." : "Выкл.";
    }

    inline const char* themeName(int theme) {

        switch (theme) {
            case 1: return "Синяя";
            case 2: return "Зелёная";
            default: return "Фиолетовая";
        }
    }

    inline void drawAvatar(
        Scene2D& scene,
        Renderer::Rectangle r,
        int avatar
    ) {

        const Color colors[] = {
            {112, 69, 212},
            {59, 130, 246},
            {16, 185, 129},
            {239, 68, 68},
            {245, 158, 11},
            {236, 72, 153},
            {99, 102, 241},
            {14, 165, 233}
        };

        const char* symbols[] = {
            "P", "X", "G", "R",
            "S", "A", "V", "N"
        };

        avatar = std::clamp(avatar, 0, 7);

        Color bg = colors[avatar];

        rectangle(scene, r, bg);

        titleFont.drawCentered(
            scene,
            symbols[avatar],
            r.x,
            r.y + r.height / 2 + 17,
            r.width,
            white,
            bg
        );
    }

    inline void drawButton(
        Scene2D& scene,
        Renderer::Rectangle r,
        const char* label,
        bool focused
    ) {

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
            r.x + 8,
            r.y + r.height / 2 + 9,
            r.width - 16,
            white,
            bg
        );
    }

    inline void drawStat(
        Scene2D& scene,
        Renderer::Rectangle r,
        const char* label,
        int value
    ) {

        rectangle(scene, r, card);

        std::string number =
            std::to_string(value);

        titleFont.drawCentered(
            scene,
            number.c_str(),
            r.x,
            r.y + 55,
            r.width,
            highlight,
            card
        );

        smallFont.drawCentered(
            scene,
            label,
            r.x,
            r.y + 92,
            r.width,
            white,
            card
        );
    }

    inline void drawOverview(
        Scene2D& scene,
        const State& state,
        const Recommendations::Statistics& stats
    ) {

        int x = layout.contentX();
        int w = layout.contentWidth();

        Renderer::Rectangle panel = {
            x, 205, w, 180
        };

        rectangle(scene, panel, card);

        Renderer::Rectangle avatar = {
            x + 24, 230, 130, 130
        };

        drawAvatar(
            scene,
            avatar,
            libraryStore.profile.avatar
        );

        titleFont.draw(
            scene,
            libraryStore.profile.name.c_str(),
            x + 180,
            270,
            white,
            card,
            w - 210
        );

        int buttonWidth = (w - 220) / 2;

        drawButton(
            scene,
            {x + 180, 300, buttonWidth, 55},
            "Изменить имя",
            state.selected == 0
        );

        drawButton(
            scene,
            {
                x + 195 + buttonWidth,
                300,
                buttonWidth,
                55
            },
            "Сменить аватар",
            state.selected == 1
        );

        regularFont.draw(
            scene,
            "Моя статистика",
            x, 430,
            white, background
        );

        const char* labels[] = {
            "Всего",
            "В планах",
            "Играю",
            "Прошёл",
            "Бросил",
            "Избранное"
        };

        int values[] = {
            stats.total,
            stats.planned,
            stats.playing,
            stats.completed,
            stats.dropped,
            stats.favorites
        };

        int statWidth = (w - 75) / 6;

        for (int i = 0; i < 6; i++) {

            drawStat(
                scene,
                {
                    x + i * (statWidth + 15),
                    450,
                    statWidth,
                    110
                },
                labels[i],
                values[i]
            );
        }

        char summary[256];

        std::snprintf(
            summary,
            sizeof(summary),
            "Средняя оценка: %.1f/10 | "
            "Оценено: %d | Заметок: %d",
            static_cast<double>(stats.averageRating),
            stats.rated,
            stats.notes
        );

        smallFont.draw(
            scene,
            summary,
            x, 605,
            secondary,
            background,
            w
        );

        char completion[96];

        std::snprintf(
            completion,
            sizeof(completion),
            "Завершено начатых игр: %d%%",
            stats.completionPercent()
        );

        smallFont.draw(
            scene,
            completion,
            x, 650,
            white, background,
            w
        );

        rectangle(
            scene,
            {x, 670, w, 16},
            card
        );

        int progressWidth =
            w * stats.completionPercent() / 100;

        if (progressWidth > 0) {

            rectangle(
                scene,
                {x, 670, progressWidth, 16},
                accent
            );
        }

        regularFont.draw(
            scene,
            "Любимые жанры",
            x, 745,
            white, background
        );

        if (stats.genres.empty()) {

            smallFont.draw(
                scene,
                "Добавляй и оценивай игры",
                x, 800,
                muted, background
            );

        } else {

            for (size_t i = 0;
                 i < stats.genres.size() && i < 4;
                 i++) {

                std::string label =
                    std::to_string(i + 1) +
                    ". " +
                    stats.genres[i].name;

                smallFont.draw(
                    scene,
                    label.c_str(),
                    x,
                    790 + static_cast<int>(i) * 40,
                    secondary,
                    background,
                    w
                );
            }
        }
    }

    inline void drawAchievements(
        Scene2D& scene,
        const Recommendations::Statistics& stats
    ) {

        int x = layout.contentX();
        int w = layout.contentWidth();

        char summary[128];

        std::snprintf(
            summary,
            sizeof(summary),
            "Получено достижений: %d / %d",
            stats.unlockedCount(),
            static_cast<int>(
                stats.achievements.size()
            )
        );

        regularFont.draw(
            scene,
            summary,
            x, 240,
            white, background,
            w
        );

        int width = (w - 20) / 2;

        for (size_t i = 0;
             i < stats.achievements.size() && i < 10;
             i++) {

            const auto& a =
                stats.achievements[i];

            int column = static_cast<int>(i % 2);
            int row = static_cast<int>(i / 2);

            Renderer::Rectangle r = {
                x + column * (width + 20),
                270 + row * 132,
                width,
                112
            };

            rectangle(scene, r, card);

            Color mark =
                a.unlocked() ? accent : border;

            rectangle(
                scene,
                {r.x + 12, r.y + 12, 8, 88},
                mark
            );

            smallFont.draw(
                scene,
                a.name.c_str(),
                r.x + 35,
                r.y + 32,
                a.unlocked() ? highlight : white,
                card,
                r.width - 50
            );

            smallFont.draw(
                scene,
                a.description.c_str(),
                r.x + 35,
                r.y + 62,
                secondary,
                card,
                r.width - 50
            );

            char progress[64];

            std::snprintf(
                progress,
                sizeof(progress),
                "%d / %d",
                std::min(a.progress, a.target),
                a.target
            );

            smallFont.draw(
                scene,
                progress,
                r.x + 35,
                r.y + 94,
                a.unlocked() ? highlight : muted,
                card
            );
        }
    }

    inline void drawSettings(
        Scene2D& scene,
        const State& state
    ) {

        int x = layout.contentX();
        int w = layout.contentWidth();

        const auto& settings =
            libraryStore.settings;

        std::string labels[] = {

            std::string("Автоматические копии: ") +
                yesNo(settings.autoBackup),

            std::string("Режим производительности: ") +
                yesNo(settings.performanceMode),

            std::string("Показывать FPS: ") +
                yesNo(settings.showFPS),

            std::string("Цветовая тема: ") +
                themeName(settings.theme),

            "Создать резервную копию",

            "Восстановить резервную копию"
        };

        for (int i = 0; i < 6; i++) {

            drawButton(
                scene,
                {
                    x,
                    225 + i * 95,
                    w,
                    75
                },
                labels[i].c_str(),
                state.selected == i
            );
        }

        if (!state.message.empty()) {

            smallFont.draw(
                scene,
                state.message.c_str(),
                x, 850,
                highlight,
                background,
                w
            );
        }

        if (state.confirmRestore) {

            Renderer::Rectangle dialog = {
                x + 50,
                340,
                w - 100,
                250
            };

            rectangle(scene, dialog, sidebar);

            regularFont.drawCentered(
                scene,
                "Восстановить сохранение?",
                dialog.x,
                dialog.y + 65,
                dialog.width,
                white,
                sidebar
            );

            smallFont.drawCentered(
                scene,
                "Текущие данные будут заменены копией",
                dialog.x,
                dialog.y + 120,
                dialog.width,
                secondary,
                sidebar
            );

            smallFont.drawCentered(
                scene,
                "X: подтвердить | O: отменить",
                dialog.x,
                dialog.y + 195,
                dialog.width,
                highlight,
                sidebar
            );
        }
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Recommendations::Statistics& stats
    ) {

        drawHeader(scene, "Профиль");

        int x = layout.contentX();
        int w = layout.contentWidth();

        const char* sections[] = {
            "Обзор",
            "Достижения",
            "Настройки"
        };

        int width = (w - 30) / 3;

        for (int i = 0; i < 3; i++) {

            Renderer::Rectangle r = {
                x + i * (width + 15),
                120,
                width,
                60
            };

            Color bg =
                state.section == i
                    ? accent
                    : card;

            rectangle(scene, r, bg);

            smallFont.drawCentered(
                scene,
                sections[i],
                r.x,
                r.y + 40,
                r.width,
                white,
                bg
            );
        }

        switch (state.section) {

            case 1:
                drawAchievements(scene, stats);
                break;

            case 2:
                drawSettings(scene, state);
                break;

            default:
                drawOverview(scene, state, stats);
                break;
        }
    }
}
