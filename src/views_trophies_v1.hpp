#pragma once
#include "trophy_locale.hpp"
#include "locales.hpp"

#include <string>
#include <algorithm>
#include <cstdio>

#include "achievement_list.hpp"
#include "views_achievements.hpp"
#include "views_history_v1.hpp"
#include "player_data.hpp"
#include "navigation.hpp"
#include "design.hpp"

namespace TrophiesV1 {

    using State = AchievementView::State;

    inline void drawCard(
        Scene2D& scene,
        Renderer::Rectangle r,
        const Recommendations::Achievement& a,
        int index,
        bool focused,
        const PlayerData::Store& player,
        const Design::Theme& theme
    ) {

        bool unlocked = a.unlocked();

        bool hidden =
            AchievementList::secret(a) &&
            !unlocked;

        auto rarity =
            AchievementList::rarity(a);

        Color rarityColor =
            AchievementView::rarityColor(rarity);

        if (focused) {

            rectangle(
                scene,
                Design::expand(r, 3),
                theme.highlight
            );
        }

        rectangle(scene, r, theme.card);

        rectangle(
            scene,
            {r.x, r.y, 5, r.height},
            unlocked ? rarityColor : theme.border
        );

        Renderer::Rectangle icon = {

            r.x + 18,
            r.y + 20,
            100,
            100
        };

        rectangle(scene, icon, theme.sidebar);

        if (hidden) {

            titleFont.drawCentered(
                scene,
                "?",
                icon.x,
                icon.y + 67,
                icon.width,
                theme.muted,
                theme.sidebar
            );

        } else {

            char path[128];

            std::snprintf(
                path,
                sizeof(path),
                "/app0/assets/trophies/%03d.jpg",
                index
            );

            if (!imageCache.draw(
                scene, path, icon
            )) {

                AchievementView::drawTrophy(
                    scene,
                    icon.x + 20,
                    icon.y + 20,
                    rarityColor
                );
            }
        }

        int tx = r.x + 138;
        int tw = r.width - 158;

        smallFont.draw(
            scene,
            hidden
                ? Locale::get(Locale::Key::Secret_achievement)
                : Locale::trophy(a.name).c_str(),
            tx,
            r.y + 30,
            unlocked
                ? rarityColor
                : theme.text,
            theme.card,
            tw
        );

        smallFont.draw(
            scene,
            hidden
                ? Locale::get(Locale::Key::Hidden_requirement)
                : Locale::trophy(a.description).c_str(),
            tx,
            r.y + 62,
            theme.secondary,
            theme.card,
            tw
        );

        std::string info =
            AchievementList::rarityName(rarity);

        if (unlocked) {

            info += Locale::get(Locale::Key::Unlocked);

        } else if (!hidden) {

            info += " | ";

            info += std::to_string(
                std::clamp(
                    a.progress,
                    0,
                    std::max(1, a.target)
                )
            );

            info += " / ";
            info += std::to_string(a.target);
        }

        smallFont.draw(
            scene,
            info.c_str(),
            tx,
            r.y + 94,
            rarityColor,
            theme.card,
            tw
        );

        if (unlocked) {

            auto it =
                player.achievementDates.find(
                    a.name
                );

            std::string date =
                it == player.achievementDates.end()
                    ? Locale::get(Locale::Key::Unknown_date)
                    : HistoryV1::formatDate(
                        it->second
                    );

            smallFont.draw(
                scene,
                date.c_str(),
                tx,
                r.y + 126,
                theme.muted,
                theme.card,
                tw
            );

        } else if (!hidden) {

            int maximum =
                std::max(1, a.target);

            int progress =
                std::clamp(
                    a.progress,
                    0,
                    maximum
                );

            int fill = static_cast<int>(
                static_cast<long long>(tw) *
                progress / maximum
            );

            rectangle(
                scene,
                {tx, r.y + 116, tw, 8},
                theme.border
            );

            if (fill > 0) {

                rectangle(
                    scene,
                    {tx, r.y + 116, fill, 8},
                    rarityColor
                );
            }
        }
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Recommendations::Statistics& stats,
        const PlayerData::Store& player,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme = design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        int total = static_cast<int>(
            stats.achievements.size()
        );

        int unlocked =
            stats.unlockedCount();

        int percent = total > 0
            ? unlocked * 100 / total
            : 0;

        int bronze = 0;
        int silver = 0;
        int gold = 0;
        int platinum = 0;

        for (const auto& a :
             stats.achievements) {

            if (!a.unlocked())
                continue;

            switch (
                AchievementList::rarity(a)
            ) {

                case AchievementList::Bronze:
                    bronze++;
                    break;

                case AchievementList::Silver:
                    silver++;
                    break;

                case AchievementList::Gold:
                    gold++;
                    break;

                case AchievementList::Platinum:
                    platinum++;
                    break;
            }
        }

        std::string summary =
            std::to_string(unlocked) +
            " / " +
            std::to_string(total) +
            Locale::get(Locale::Key::achievements) +
            std::to_string(percent) +
            "%";

        regularFont.draw(
            scene,
            summary.c_str(),
            x, 225,
            theme.text,
            theme.background,
            w
        );

        rectangle(
            scene,
            {x, 240, w, 10},
            theme.border
        );

        int fill = w * percent / 100;

        if (fill > 0) {

            rectangle(
                scene,
                {x, 240, fill, 10},
                theme.accent
            );
        }

        const char* labels[] = {

            Locale::get(Locale::Key::Bronze),
            Locale::get(Locale::Key::Silver),
            Locale::get(Locale::Key::Gold),
            Locale::get(Locale::Key::Platinum)
        };

        int values[] = {
            bronze,
            silver,
            gold,
            platinum
        };

        const Color colors[] = {

            {181, 130, 85},
            {192, 199, 209},
            {232, 189, 73},
            {140, 201, 255}
        };

        int badgeWidth = (w - 45) / 4;

        for (int i = 0; i < 4; i++) {

            Renderer::Rectangle r = {

                x + i * (badgeWidth + 15),
                270,
                badgeWidth,
                50
            };

            rectangle(scene, r, theme.card);

            std::string label =
                std::string(labels[i]) +
                ": " +
                std::to_string(values[i]);

            smallFont.drawCentered(
                scene,
                label.c_str(),
                r.x,
                r.y + 34,
                r.width,
                colors[i],
                theme.card
            );
        }

        std::string filter =
            std::string(Locale::get(Locale::Key::Square_hint)) +
            AchievementView::filterName(
                state.filter
            );

        smallFont.draw(
            scene,
            filter.c_str(),
            x, 355,
            theme.secondary,
            theme.background,
            w
        );

        if (state.items.empty()) {

            regularFont.drawCentered(
                scene,
                Locale::get(Locale::Key::No_achievements),
                x, 600, w,
                theme.muted,
                theme.background
            );

            return;
        }

        int width = (w - 20) / 2;

        int first = state.scrollRow * 2;

        for (int i = 0; i < 8; i++) {

            int position = first + i;

            if (position >= static_cast<int>(
                state.items.size()
            ))
                break;

            int id = state.items[position];

            if (id < 0 ||
                id >= static_cast<int>(
                    stats.achievements.size()
                ))
                continue;

            Renderer::Rectangle r = {

                x + (i % 2) * (width + 20),
                375 + (i / 2) * 148,

                width,
                138
            };

            drawCard(
                scene,
                r,
                stats.achievements[id],
                id,
                position == state.selected,
                player,
                theme
            );
        }

        rectangle(
            scene,
            layout.footer(),
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::Square_Filter_D_pad_Navigate_Triangle_Profile),
            layout.sidebarWidth(),
            1050,
            1920 - layout.sidebarWidth(),
            theme.text,
            theme.sidebar
        );
    }
}
