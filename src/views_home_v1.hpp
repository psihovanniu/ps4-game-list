#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>

#include "navigation.hpp"
#include "design.hpp"
#include "player_data.hpp"
#include "recommendations.hpp"

namespace HomeV1 {

    struct State {

        int selected = 0;

        const Catalog::Game* featured = nullptr;

        std::vector<const Catalog::Game*> recent;
        std::vector<const Catalog::Game*> recommended;

        bool showingRecent = true;

        void rebuild(
            const Catalog::Database& database,
            const Lib::Store& library,
            const PlayerData::Store& player
        ) {

            recent.clear();

            for (int id : player.recentGames(7)) {

                const auto* game =
                    database.findById(id);

                if (game)
                    recent.push_back(game);
            }

            recommended =
                Recommendations::recommend(
                    database,
                    library,
                    8
                );

            featured = recommended.empty()
                ? nullptr
                : recommended.front();

            if (!featured &&
                !database.all().empty()) {

                featured =
                    &database.all().front();
            }

            if (featured) {

                recommended.erase(

                    std::remove(
                        recommended.begin(),
                        recommended.end(),
                        featured
                    ),

                    recommended.end()
                );
            }

            if (recommended.size() > 7)
                recommended.resize(7);

            if (recent.empty())
                showingRecent = false;

            updateSelection();
        }

        const std::vector<
            const Catalog::Game*
        >& visibleGames() const {

            return showingRecent
                ? recent
                : recommended;
        }

        void updateSelection() {

            selected = std::clamp(
                selected,
                0,
                2 + static_cast<int>(
                    visibleGames().size()
                )
            );
        }

        void toggleSection() {

            showingRecent = !showingRecent;

            selected = 2;

            updateSelection();
        }

        bool move(int dx, int dy) {

            int previous = selected;

            if (dy < 0 && selected >= 3) {

                selected = 0;

            } else if (dy > 0 &&
                       selected < 3 &&
                       !visibleGames().empty()) {

                selected = 3;

            } else if (dx != 0) {

                if (selected < 3) {

                    selected = std::clamp(
                        selected + dx,
                        0, 2
                    );

                } else {

                    selected = std::clamp(
                        selected + dx,
                        3,
                        2 + static_cast<int>(
                            visibleGames().size()
                        )
                    );
                }
            }

            updateSelection();

            return previous != selected;
        }

        const Catalog::Game* current() const {

            if (selected == 0)
                return featured;

            if (selected < 3)
                return nullptr;

            size_t index =
                static_cast<size_t>(
                    selected - 3
                );

            const auto& items =
                visibleGames();

            if (index >= items.size())
                return nullptr;

            return items[index];
        }
    };

    inline void drawButton(
        Scene2D& scene,
        Renderer::Rectangle r,
        const char* text,
        bool focused,
        const Design::Theme& theme
    ) {

        if (focused) {

            rectangle(
                scene,
                Design::expand(r, 3),
                theme.highlight
            );
        }

        Color bg = focused
            ? theme.accent
            : theme.card;

        rectangle(scene, r, bg);

        smallFont.drawCentered(
            scene,
            text,
            r.x,
            r.y + r.height / 2 + 9,
            r.width,
            theme.text,
            bg
        );
    }

    inline void drawHero(
        Scene2D& scene,
        const State& state,
        const Navigation::Layout& layout,
        const Design::Theme& theme
    ) {

        auto r = layout.hero();

        rectangle(scene, r, theme.card);

        int infoWidth = r.width * 42 / 100;

        Renderer::Rectangle artwork = {

            r.x + infoWidth,
            r.y,
            r.width - infoWidth,
            r.height
        };

        if (state.featured) {

            imageCache.draw(
                scene,
                assetRoot +
                    state.featured->image,
                artwork
            );
        }

        rectangle(
            scene,
            {
                r.x,
                r.y,
                infoWidth,
                r.height
            },
            theme.card
        );

        smallFont.draw(
            scene,
            Locale::get(Locale::Key::TODAY_S_PICKS),
            r.x + 30,
            r.y + 45,
            theme.highlight,
            theme.card,
            infoWidth - 60
        );

        if (state.featured) {

            auto lines =
                GamePage::wrapText(
                    titleFont,
                    state.featured->name,
                    infoWidth - 60
                );

            for (size_t i = 0;
                 i < lines.size() && i < 2;
                 i++) {

                titleFont.draw(
                    scene,
                    lines[i].c_str(),
                    r.x + 30,
                    r.y + 105 +
                        static_cast<int>(i) * 55,
                    theme.text,
                    theme.card,
                    infoWidth - 60
                );
            }

            char meta[96];

            std::snprintf(
                meta,
                sizeof(meta),
                "%d | RAWG: %.1f / 5",
                state.featured->year,
                static_cast<double>(
                    state.featured->rating
                )
            );

            smallFont.draw(
                scene,
                meta,
                r.x + 30,
                r.y + 215,
                theme.secondary,
                theme.card,
                infoWidth - 60
            );

        } else {

            regularFont.draw(
                scene,
                Locale::get(Locale::Key::Empty_catalog),
                r.x + 30,
                r.y + 125,
                theme.text,
                theme.card,
                infoWidth - 60
            );
        }

        drawButton(
            scene,
            {
                r.x + 30,
                r.y + 255,
                infoWidth - 60,
                60
            },
            Locale::get(Locale::Key::Open_game),
            state.selected == 0,
            theme
        );
    }

    inline void drawCover(
        Scene2D& scene,
        Renderer::Rectangle r,
        const Catalog::Game* game,
        bool focused,
        const Design::Theme& theme,
        float animation
    ) {

        if (!game)
            return;

        if (focused) {

            int outline =
                3 + static_cast<int>(
                    Design::clamp01(animation)
                    * 2
                );

            rectangle(
                scene,
                Design::expand(r, outline),
                theme.highlight
            );
        }

        rectangle(scene, r, theme.card);

        if (!imageCache.draw(
            scene,
            assetRoot + game->cover,
            r
        )) {

            smallFont.drawCentered(
                scene,
                game->name.c_str(),
                r.x + 8,
                r.y + r.height / 2,
                r.width - 16,
                theme.text,
                theme.card
            );
        }
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme = design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            Locale::get(Locale::Key::Home),
            x,
            85,
            theme.text,
            theme.background,
            w
        );

        drawHero(
            scene,
            state,
            layout,
            theme
        );

        int buttonWidth = (w - 24) / 2;

        drawButton(
            scene,
            {x, 485, buttonWidth, 55},
            Locale::get(Locale::Key::What_to_play),
            state.selected == 1,
            theme
        );

        drawButton(
            scene,
            {
                x + buttonWidth + 24,
                485,
                buttonWidth,
                55
            },
            state.showingRecent
                ? Locale::get(Locale::Key::Show_recommendations)
                : Locale::get(Locale::Key::Show_history),
            state.selected == 2,
            theme
        );

        regularFont.draw(
            scene,
            state.showingRecent
                ? Locale::get(Locale::Key::Recently_viewed)
                : Locale::get(Locale::Key::Picked_for_you),
            x,
            580,
            theme.text,
            theme.background,
            w
        );

        const auto& games =
            state.visibleGames();

        if (games.empty()) {

            regularFont.drawCentered(
                scene,
                state.showingRecent
                    ? Locale::get(Locale::Key::No_games_viewed_yet)
                    : Locale::get(Locale::Key::No_new_recommendations),
                x,
                730,
                w,
                theme.muted,
                theme.background
            );

            return;
        }

        for (size_t i = 0;
             i < games.size() && i < 7;
             i++) {

            drawCover(
                scene,
                layout.homeCover(
                    static_cast<int>(i)
                ),
                games[i],
                state.selected ==
                    3 + static_cast<int>(i),
                theme,
                design.selection.value
            );
        }

        const auto* selected =
            state.current();

        if (selected && state.selected >= 3) {

            smallFont.draw(
                scene,
                selected->name.c_str(),
                x,
                945,
                theme.secondary,
                theme.background,
                w
            );
        }
    }
}
