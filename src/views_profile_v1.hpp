#pragma once

#include <string>
#include <algorithm>
#include <cstdio>

#include "design.hpp"
#include "navigation.hpp"
#include "player_data.hpp"
#include "recommendations.hpp"
#include "views_home_v1.hpp"

namespace ProfileV1 {

    enum Section {
        Overview,
        Trophies,
        SectionCount
    };

    struct State {

        int section = Overview;
        int selected = 0;

        bool avatarOpen = false;
        int avatarSelected = 0;

        void nextSection() {

            section =
                (section + 1) % SectionCount;

            selected = 0;
        }

        void move(int delta) {

            selected = std::clamp(
                selected + delta, 0, 1
            );
        }

        void moveAvatar(int dx, int dy) {

            int x = avatarSelected % 4;
            int y = avatarSelected / 4;

            x = std::clamp(x + dx, 0, 3);
            y = std::clamp(y + dy, 0, 1);

            avatarSelected = y * 4 + x;
        }
    };

    inline void drawAvatar(
        Scene2D& scene,
        Renderer::Rectangle r,
        int avatar,
        const Design::Theme& theme
    ) {

        avatar = std::clamp(avatar, 0, 7);

        rectangle(scene, r, theme.card);

        std::string path =
            "/app0/assets/avatars/" +
            std::to_string(avatar) +
            ".jpg";

        if (imageCache.draw(scene, path, r))
            return;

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

        rectangle(scene, r, colors[avatar]);

        titleFont.drawCentered(
            scene,
            "P",
            r.x,
            r.y + r.height / 2 + 17,
            r.width,
            theme.text,
            colors[avatar]
        );
    }

    inline void drawStat(
        Scene2D& scene,
        Renderer::Rectangle r,
        const std::string& label,
        const std::string& value,
        const Design::Theme& theme
    ) {

        rectangle(scene, r, theme.card);

        titleFont.drawCentered(
            scene,
            value.c_str(),
            r.x,
            r.y + 65,
            r.width,
            theme.highlight,
            theme.card
        );

        smallFont.drawCentered(
            scene,
            label.c_str(),
            r.x,
            r.y + 105,
            r.width,
            theme.secondary,
            theme.card
        );
    }

    inline void drawProgress(
        Scene2D& scene,
        Renderer::Rectangle r,
        int value,
        int maximum,
        const Design::Theme& theme
    ) {

        rectangle(scene, r, theme.border);

        int fill = static_cast<int>(
            static_cast<long long>(r.width) *
            std::clamp(
                value, 0, std::max(1, maximum)
            ) /
            std::max(1, maximum)
        );

        if (fill > 0) {

            rectangle(
                scene,
                {r.x, r.y, fill, r.height},
                theme.accent
            );
        }
    }

    inline void drawAvatarMenu(
        Scene2D& scene,
        const State& state,
        const Design::Theme& theme
    ) {

        Renderer::Rectangle panel = {
            410, 180, 1100, 720
        };

        rectangle(
            scene,
            Design::expand(panel, 4),
            theme.border
        );

        rectangle(scene, panel, theme.sidebar);

        titleFont.draw(
            scene,
            "Выбери аватар",
            450, 255,
            theme.text,
            theme.sidebar,
            1020
        );

        for (int i = 0; i < 8; i++) {

            Renderer::Rectangle r = {

                485 + (i % 4) * 245,
                300 + (i / 4) * 245,

                210, 210
            };

            if (i == state.avatarSelected) {

                rectangle(
                    scene,
                    Design::expand(r, 5),
                    theme.highlight
                );
            }

            drawAvatar(
                scene, r, i, theme
            );
        }

        smallFont.drawCentered(
            scene,
            "X: сохранить | O: отменить",
            panel.x,
            865,
            panel.width,
            theme.secondary,
            theme.sidebar
        );
    }

    inline void drawOverview(
        Scene2D& scene,
        const State& state,
        const Lib::Store& library,
        const PlayerData::Store& player,
        const Recommendations::Statistics& stats,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme = design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        int xp = player.calculateXP(
            library,
            stats.unlockedCount()
        );

        int level = player.level(xp);
        int progress = player.levelProgress(xp);

        rectangle(
            scene,
            {x, 205, w, 250},
            theme.card
        );

        drawAvatar(
            scene,
            {x + 25, 230, 180, 180},
            library.profile.avatar,
            theme
        );

        int tx = x + 235;
        int tw = w - 265;

        titleFont.draw(
            scene,
            library.profile.name.c_str(),
            tx, 265,
            theme.text,
            theme.card,
            tw
        );

        std::string levelText =
            "Уровень " +
            std::to_string(level) +
            " | " +
            std::to_string(xp) +
            " XP";

        regularFont.draw(
            scene,
            levelText.c_str(),
            tx, 310,
            theme.highlight,
            theme.card,
            tw
        );

        drawProgress(
            scene,
            {tx, 330, tw, 12},
            progress,
            500,
            theme
        );

        std::string nextLevel =
            std::to_string(progress) +
            " / 500 XP до нового уровня";

        smallFont.draw(
            scene,
            nextLevel.c_str(),
            tx, 375,
            theme.secondary,
            theme.card,
            tw
        );

        int bw = (tw - 20) / 2;

        HomeV1::drawButton(
            scene,
            {tx, 390, bw, 45},
            "Изменить имя",
            state.selected == 0,
            theme
        );

        HomeV1::drawButton(
            scene,
            {tx + bw + 20, 390, bw, 45},
            "Сменить аватар",
            state.selected == 1,
            theme
        );

        regularFont.draw(
            scene,
            "Игровая статистика",
            x, 500,
            theme.text,
            theme.background,
            w
        );

        const std::string labels[] = {

            "Пройдено",
            "Сейчас играю",
            "В планах",
            "Избранное",
            "Оценено",
            "Достижения",
            "Игровое время",
            "Коллекции"
        };

        std::string values[] = {

            std::to_string(stats.completed),
            std::to_string(stats.playing),
            std::to_string(stats.planned),
            std::to_string(stats.favorites),
            std::to_string(stats.rated),

            std::to_string(
                stats.unlockedCount()
            ) + "/100",

            std::to_string(
                player.totalMinutes() / 60
            ) + " ч",

            std::to_string(
                player.collections.size()
            )
        };

        int sw = (w - 60) / 4;

        for (int i = 0; i < 8; i++) {

            drawStat(
                scene,
                {
                    x + (i % 4) * (sw + 20),
                    520 + (i / 4) * 145,
                    sw,
                    130
                },
                labels[i],
                values[i],
                theme
            );
        }

        regularFont.draw(
            scene,
            "Любимые жанры",
            x, 850,
            theme.text,
            theme.background,
            w
        );

        std::string genres;

        for (size_t i = 0;
             i < stats.genres.size() && i < 5;
             i++) {

            if (!genres.empty())
                genres += " | ";

            genres += stats.genres[i].name;
        }

        smallFont.draw(
            scene,
            genres.empty()
                ? "Пока недостаточно данных"
                : genres.c_str(),
            x, 895,
            theme.highlight,
            theme.background,
            w
        );

        char average[96];

        std::snprintf(
            average,
            sizeof(average),
            "Средняя оценка: %.1f/10",
            static_cast<double>(
                stats.averageRating
            )
        );

        smallFont.draw(
            scene,
            average,
            x, 950,
            theme.secondary,
            theme.background,
            w
        );
    }

    inline void drawHeader(
        Scene2D& scene,
        const State& state,
        const Navigation::Layout& layout,
        const Design::Theme& theme
    ) {

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            "Профиль",
            x, 85,
            theme.text,
            theme.background,
            w
        );

        int bw = (w - 20) / 2;

        HomeV1::drawButton(
            scene,
            {x, 120, bw, 60},
            "Обзор",
            state.section == Overview,
            theme
        );

        HomeV1::drawButton(
            scene,
            {x + bw + 20, 120, bw, 60},
            "Достижения",
            state.section == Trophies,
            theme
        );
    }
}
