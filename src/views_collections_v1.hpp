#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>

#include "player_data.hpp"
#include "navigation.hpp"
#include "design.hpp"
#include "views_home_v1.hpp"

namespace CollectionsV1 {

    constexpr int VISIBLE_COLLECTIONS = 6;

    struct State {

        int selected = 0;
        int scroll = 0;

        int openedId = 0;

        bool confirmDelete = false;

        Navigation::Grid grid;

        std::vector<const Catalog::Game*> games;

        void updateScroll(int count) {

            selected = std::clamp(
                selected, 0, count
            );

            if (selected < scroll)
                scroll = selected;

            if (selected >= scroll +
                VISIBLE_COLLECTIONS) {

                scroll = selected -
                    VISIBLE_COLLECTIONS + 1;
            }

            scroll = std::clamp(
                scroll,
                0,
                std::max(
                    0,
                    count + 1 -
                    VISIBLE_COLLECTIONS
                )
            );
        }

        void move(int delta, int count) {

            selected += delta;

            updateScroll(count);
        }

        int currentId(
            const PlayerData::Store& player
        ) const {

            if (selected <= 0 ||
                selected >
                static_cast<int>(
                    player.collections.size()
                ))
                return 0;

            return player.collections[
                selected - 1
            ].id;
        }

        void rebuild(
            const PlayerData::Store& player,
            const Catalog::Database& database,
            int columns
        ) {

            games.clear();

            for (const auto& collection :
                 player.collections) {

                if (collection.id != openedId)
                    continue;

                for (int id : collection.games) {

                    const auto* game =
                        database.findById(id);

                    if (game)
                        games.push_back(game);
                }

                grid.configure(
                    static_cast<int>(games.size()),
                    columns,
                    2
                );

                return;
            }

            openedId = 0;

            grid.configure(0, columns, 2);

            updateScroll(
                static_cast<int>(
                    player.collections.size()
                )
            );
        }

        bool open(
            int id,
            const PlayerData::Store& player,
            const Catalog::Database& database,
            int columns
        ) {

            if (id <= 0)
                return false;

            openedId = id;

            grid.reset();

            rebuild(
                player,
                database,
                columns
            );

            return openedId != 0;
        }

        void close() {

            openedId = 0;

            games.clear();

            grid.reset();

            confirmDelete = false;
        }

        const Catalog::Game* currentGame() const {

            if (grid.selected < 0 ||
                grid.selected >=
                static_cast<int>(games.size()))
                return nullptr;

            return games[grid.selected];
        }
    };

    inline const PlayerData::Collection* find(
        const PlayerData::Store& player,
        int id
    ) {

        for (const auto& collection :
             player.collections) {

            if (collection.id == id)
                return &collection;
        }

        return nullptr;
    }

    inline void drawCollectionCard(
        Scene2D& scene,
        Renderer::Rectangle r,
        const PlayerData::Collection& collection,
        const Catalog::Database& database,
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

        rectangle(scene, r, theme.card);

        int artworkWidth = 250;

        Renderer::Rectangle artwork = {
            r.x + 12,
            r.y + 10,
            artworkWidth,
            r.height - 20
        };

        rectangle(
            scene,
            artwork,
            theme.sidebar
        );

        int shown = 0;

        for (int id : collection.games) {

            const auto* game =
                database.findById(id);

            if (!game)
                continue;

            Renderer::Rectangle cover = {
                artwork.x + 8 + shown * 77,
                artwork.y + 5,
                70,
                105
            };

            HomeV1::drawCover(
                scene,
                cover,
                game,
                false,
                theme,
                1.0f
            );

            shown++;

            if (shown >= 3)
                break;
        }

        if (shown == 0) {

            titleFont.drawCentered(
                scene,
                "+",
                artwork.x,
                artwork.y + 75,
                artwork.width,
                theme.muted,
                theme.sidebar
            );
        }

        int tx = r.x + artworkWidth + 40;

        int tw = r.width -
            artworkWidth - 60;

        regularFont.draw(
            scene,
            collection.name.c_str(),
            tx,
            r.y + 48,
            theme.text,
            theme.card,
            tw
        );

        std::string info =
            Locale::get(Locale::Key::Games_152) +
            std::to_string(
                collection.games.size()
            );

        smallFont.draw(
            scene,
            info.c_str(),
            tx,
            r.y + 92,
            theme.secondary,
            theme.card,
            tw
        );
    }

    inline void drawList(
        Scene2D& scene,
        const State& state,
        const PlayerData::Store& player,
        const Catalog::Database& database,
        const Navigation::Layout& layout,
        const Design::Theme& theme
    ) {

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            Locale::get(Locale::Key::My_collections),
            x, 85,
            theme.text,
            theme.background,
            w
        );

        std::string summary =
            Locale::get(Locale::Key::Collections_154) +
            std::to_string(
                player.collections.size()
            );

        smallFont.draw(
            scene,
            summary.c_str(),
            x, 130,
            theme.secondary,
            theme.background,
            w
        );

        for (int i = 0;
             i < VISIBLE_COLLECTIONS;
             i++) {

            int index = state.scroll + i;

            if (index >
                static_cast<int>(
                    player.collections.size()
                ))
                break;

            Renderer::Rectangle r = {
                x,
                160 + i * 133,
                w,
                125
            };

            if (index == 0) {

                HomeV1::drawButton(
                    scene,
                    r,
                    Locale::get(Locale::Key::New_collection),
                    state.selected == 0,
                    theme
                );

                continue;
            }

            drawCollectionCard(
                scene,
                r,
                player.collections[index - 1],
                database,
                index == state.selected,
                theme
            );
        }
    }

    inline void drawOpened(
        Scene2D& scene,
        const State& state,
        const PlayerData::Collection& collection,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme = design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            collection.name.c_str(),
            x, 85,
            theme.text,
            theme.background,
            w
        );

        std::string summary =
            Locale::get(Locale::Key::Games_in_collection) +
            std::to_string(
                state.games.size()
            );

        smallFont.draw(
            scene,
            summary.c_str(),
            x, 145,
            theme.secondary,
            theme.background,
            w
        );

        if (state.games.empty()) {

            regularFont.drawCentered(
                scene,
                Locale::get(Locale::Key::Empty_collection),
                x, 480, w,
                theme.text,
                theme.background
            );

            smallFont.drawCentered(
                scene,
                Locale::get(Locale::Key::Add_games_from_their_pages),
                x, 535, w,
                theme.muted,
                theme.background
            );

            return;
        }

        int first = state.grid.firstVisible();

        int visible =
            state.grid.visibleCount();

        for (int i = 0; i < visible; i++) {

            int index = first + i;

            if (index >=
                static_cast<int>(
                    state.games.size()
                ))
                break;

            HomeV1::drawCover(
                scene,
                layout.cover(i),
                state.games[index],
                index == state.grid.selected,
                theme,
                design.selection.value
            );
        }

        const auto* game =
            state.currentGame();

        if (game) {

            smallFont.draw(
                scene,
                game->name.c_str(),
                x, 980,
                theme.secondary,
                theme.background,
                w
            );
        }
    }

    inline void drawDeleteDialog(
        Scene2D& scene,
        const Design::Theme& theme
    ) {

        Renderer::Rectangle r = {
            460, 340, 1000, 400
        };

        rectangle(
            scene,
            Design::expand(r, 4),
            theme.border
        );

        rectangle(scene, r, theme.sidebar);

        titleFont.drawCentered(
            scene,
            Locale::get(Locale::Key::Delete_collection),
            r.x,
            r.y + 90,
            r.width,
            theme.text,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::Games_and_progress_will_be_kept),
            r.x,
            r.y + 180,
            r.width,
            theme.secondary,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::X_Delete_O_Cancel),
            r.x,
            r.y + 315,
            r.width,
            theme.highlight,
            theme.sidebar
        );
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const PlayerData::Store& player,
        const Catalog::Database& database,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme = design.colors();

        const auto* collection =
            find(player, state.openedId);

        if (collection) {

            drawOpened(
                scene,
                state,
                *collection,
                layout,
                design
            );

        } else {

            drawList(
                scene,
                state,
                player,
                database,
                layout,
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
            collection
                ? Locale::get(Locale::Key::X_Open_Square_Remove_O_Back)
                : Locale::get(Locale::Key::X_Select_Triangle_Rename_Square_Delete),
            layout.sidebarWidth(),
            1050,
            1920 - layout.sidebarWidth(),
            theme.text,
            theme.sidebar
        );

        if (state.confirmDelete) {

            drawDeleteDialog(
                scene,
                theme
            );
        }
    }
}
