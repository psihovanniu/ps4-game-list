#pragma once
#include "locales.hpp"

#include <vector>
#include <string>
#include <algorithm>

#include "achievement_list.hpp"

namespace AchievementView {

    constexpr int COLUMNS = 2;
    constexpr int ROWS = 4;
    constexpr int VISIBLE = COLUMNS * ROWS;

    struct State {

        int filter = 0;
        int selected = 0;
        int scrollRow = 0;

        std::vector<int> items;

        void rebuild(
            const Recommendations::Statistics& stats
        ) {

            items.clear();

            for (size_t i = 0;
                 i < stats.achievements.size();
                 i++) {

                const auto& a =
                    stats.achievements[i];

                bool include = false;

                switch (filter) {

                    case 1:
                        include = a.unlocked();
                        break;

                    case 2:
                        include = !a.unlocked();
                        break;

                    case 3:
                        include =
                            AchievementList::rarity(a) ==
                            AchievementList::Bronze;
                        break;

                    case 4:
                        include =
                            AchievementList::rarity(a) ==
                            AchievementList::Silver;
                        break;

                    case 5:
                        include =
                            AchievementList::rarity(a) ==
                            AchievementList::Gold;
                        break;

                    case 6:
                        include =
                            AchievementList::rarity(a) ==
                            AchievementList::Platinum;
                        break;

                    default:
                        include = true;
                        break;
                }

                if (include)
                    items.push_back(
                        static_cast<int>(i)
                    );
            }

            updateScroll();
        }

        void updateScroll() {

            if (items.empty()) {

                selected = 0;
                scrollRow = 0;

                return;
            }

            selected = std::clamp(
                selected,
                0,
                static_cast<int>(items.size()) - 1
            );

            int row = selected / COLUMNS;

            if (row < scrollRow)
                scrollRow = row;

            if (row >= scrollRow + ROWS)
                scrollRow = row - ROWS + 1;

            int totalRows =
                (static_cast<int>(items.size()) +
                 COLUMNS - 1) / COLUMNS;

            scrollRow = std::clamp(
                scrollRow,
                0,
                std::max(0, totalRows - ROWS)
            );
        }

        void move(int direction) {

            selected += direction;

            updateScroll();
        }

        void nextFilter(
            const Recommendations::Statistics& stats
        ) {

            filter = (filter + 1) % 7;

            selected = 0;
            scrollRow = 0;

            rebuild(stats);
        }
    };

    inline const char* filterName(int filter) {

        switch (filter) {

            case 1: return Locale::get(Locale::Key::Unlocked_filter);
            case 2: return Locale::get(Locale::Key::Locked);
            case 3: return Locale::get(Locale::Key::Bronze);
            case 4: return Locale::get(Locale::Key::Silver);
            case 5: return Locale::get(Locale::Key::Gold);
            case 6: return Locale::get(Locale::Key::Platinum);

            default: return Locale::get(Locale::Key::All_achievements);
        }
    }

    inline Color rarityColor(
        AchievementList::Rarity rarity
    ) {

        switch (rarity) {

            case AchievementList::Platinum:
                return {140, 201, 255};

            case AchievementList::Gold:
                return {232, 189, 73};

            case AchievementList::Silver:
                return {192, 199, 209};

            default:
                return {181, 130, 85};
        }
    }

    inline void drawTrophy(
        Scene2D& scene,
        int x,
        int y,
        Color color
    ) {

        // Trophy drawn using rectangles.
        // No additional font or image required.

        rectangle(
            scene,
            {x + 12, y + 4, 36, 30},
            color
        );

        rectangle(
            scene,
            {x + 17, y + 34, 26, 7},
            color
        );

        rectangle(
            scene,
            {x + 26, y + 41, 8, 12},
            color
        );

        rectangle(
            scene,
            {x + 14, y + 53, 32, 7},
            color
        );

        rectangle(
            scene,
            {x + 3, y + 9, 7, 18},
            color
        );

        rectangle(
            scene,
            {x + 3, y + 24, 12, 6},
            color
        );

        rectangle(
            scene,
            {x + 50, y + 9, 7, 18},
            color
        );

        rectangle(
            scene,
            {x + 45, y + 24, 12, 6},
            color
        );
    }

    inline void drawCard(
        Scene2D& scene,
        Renderer::Rectangle r,
        const Recommendations::Achievement& a,
        bool focused
    ) {

        bool unlocked = a.unlocked();

        bool hidden =
            AchievementList::secret(a) &&
            !unlocked;

        auto rarity =
            AchievementList::rarity(a);

        Color trophyColor =
            rarityColor(rarity);

        Color iconColor =
            unlocked ? trophyColor : muted;

        if (focused) {

            rectangle(
                scene,
                {
                    r.x - 3,
                    r.y - 3,
                    r.width + 6,
                    r.height + 6
                },
                highlight
            );
        }

        rectangle(scene, r, card);

        rectangle(
            scene,
            {r.x, r.y, 5, r.height},
            unlocked ? trophyColor : border
        );

        Renderer::Rectangle icon = {
            r.x + 16,
            r.y + 20,
            80,
            80
        };

        rectangle(scene, icon, sidebar);

        if (hidden) {

            titleFont.drawCentered(
                scene,
                "?",
                icon.x,
                icon.y + 57,
                icon.width,
                muted,
                sidebar
            );

        } else {

            drawTrophy(
                scene,
                icon.x + 10,
                icon.y + 10,
                iconColor
            );
        }

        int tx = r.x + 112;
        int tw = r.width - 128;

        smallFont.draw(
            scene,
            hidden
                ? "Секретное достижение"
                : a.name.c_str(),
            tx,
            r.y + 30,
            unlocked ? trophyColor : white,
            card,
            tw
        );

        smallFont.draw(
            scene,
            hidden
                ? "Условие скрыто"
                : a.description.c_str(),
            tx,
            r.y + 60,
            secondary,
            card,
            tw
        );

        std::string info =
            AchievementList::rarityName(rarity);

        if (unlocked) {

            info += " | Получено";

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
            r.y + 90,
            unlocked ? trophyColor : muted,
            card,
            tw
        );

        if (!hidden) {

            int progress = std::clamp(
                a.progress,
                0,
                std::max(1, a.target)
            );

            int fill =
                tw * progress /
                std::max(1, a.target);

            rectangle(
                scene,
                {tx, r.y + 108, tw, 6},
                border
            );

            if (fill > 0) {

                rectangle(
                    scene,
                    {tx, r.y + 108, fill, 6},
                    trophyColor
                );
            }
        }
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Recommendations::Statistics& stats
    ) {

        int x = layout.contentX();
        int w = layout.contentWidth();

        int total = static_cast<int>(
            stats.achievements.size()
        );

        int unlocked = stats.unlockedCount();

        int percent = total > 0
            ? unlocked * 100 / total
            : 0;

        std::string summary =
            std::to_string(unlocked) +
            " / " +
            std::to_string(total) +
            " | " +
            std::to_string(percent) +
            "%";

        regularFont.draw(
            scene,
            summary.c_str(),
            x,
            225,
            white,
            background,
            w
        );

        rectangle(
            scene,
            {x, 240, w, 10},
            border
        );

        int fill = w * percent / 100;

        if (fill > 0) {

            rectangle(
                scene,
                {x, 240, fill, 10},
                accent
            );
        }

        std::string filter =
            std::string(Locale::get(Locale::Key::Square_hint)) +
            filterName(state.filter);

        smallFont.draw(
            scene,
            filter.c_str(),
            x,
            285,
            secondary,
            background,
            w
        );

        if (state.items.empty()) {

            regularFont.drawCentered(
                scene,
                "Нет достижений",
                x,
                530,
                w,
                muted,
                background
            );

            return;
        }

        int width = (w - 20) / COLUMNS;

        int first =
            state.scrollRow * COLUMNS;

        for (int i = 0; i < VISIBLE; i++) {

            int index = first + i;

            if (index >=
                static_cast<int>(state.items.size()))
                break;

            int id = state.items[index];

            if (id < 0 ||
                id >= static_cast<int>(
                    stats.achievements.size()
                ))
                continue;

            int column = i % COLUMNS;
            int row = i / COLUMNS;

            Renderer::Rectangle r = {
                x + column * (width + 20),
                310 + row * 145,
                width,
                130
            };

            drawCard(
                scene,
                r,
                stats.achievements[id],
                index == state.selected
            );
        }

        std::string position =
            std::to_string(state.selected + 1) +
            " / " +
            std::to_string(state.items.size());

        smallFont.draw(
            scene,
            position.c_str(),
            x,
            935,
            muted,
            background,
            w
        );
    }
}
