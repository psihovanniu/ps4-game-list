#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>

#include "design.hpp"
#include "player_data.hpp"
#include "game_page.hpp"
#include "views_home_v1.hpp"

namespace GameScreenV1 {

    enum Action {
        Status = 0,
        Favorite,
        Rating,
        Playtime,
        Collections,
        Notes,
        ActionCount
    };

    constexpr int DESCRIPTION_LINES = 6;

    struct State {
        bool open = false;

        int gameId = 0;
        int sourcePage = 0;

        int selected = 0;
        int descScroll = 0;
        int noteScroll = 0;

        bool showNotes = false;

        bool ratingOpen = false;
        int ratingValue = 0;

        bool playtimeOpen = false;
        int playtimeValue = 0;

        bool collectionsOpen = false;
        int collectionSelected = 0;
        int collectionScroll = 0;

        std::vector<std::string> description;
        std::vector<std::string> notes;

        void reset() {
            *this = State{};
        }

        void enter(
            const Catalog::Game& game,
            const Lib::Entry& entry,
            int from
        ) {
            reset();

            open = true;
            gameId = game.id;
            sourcePage = from;

            description = GamePage::wrapText(
                smallFont,
                GamePage::cleanText(
                    game.description
                ),
                1120
            );

            refreshNotes(entry.notes);
        }

        void refreshNotes(
            const std::string& value
        ) {
            notes = GamePage::wrapText(
                smallFont,
                value,
                1120
            );

            noteScroll = 0;
        }

        bool move(int dx, int dy) {
            int previous = selected;

            int column = selected % 2;
            int row = selected / 2;

            column = std::clamp(
                column + dx, 0, 1
            );

            row = std::clamp(
                row + dy, 0, 2
            );

            selected = row * 2 + column;

            return selected != previous;
        }

        void scrollText(int delta) {
            auto& position =
                showNotes ? noteScroll : descScroll;

            const auto& lines =
                showNotes ? notes : description;

            int maximum = std::max(
                0,
                static_cast<int>(lines.size()) -
                    DESCRIPTION_LINES
            );

            position = std::clamp(
                position + delta,
                0,
                maximum
            );
        }

        void moveCollection(
            int delta,
            int count
        ) {
            if (count <= 0) {
                collectionSelected = 0;
                collectionScroll = 0;
                return;
            }

            collectionSelected = std::clamp(
                collectionSelected + delta,
                0,
                count - 1
            );

            if (collectionSelected <
                collectionScroll) {
                collectionScroll =
                    collectionSelected;
            }

            if (collectionSelected >=
                collectionScroll + 7) {
                collectionScroll =
                    collectionSelected - 6;
            }

            collectionScroll = std::clamp(
                collectionScroll,
                0,
                std::max(0, count - 7)
            );
        }
    };

    inline std::string formatTime(int minutes) {
        minutes = std::max(0, minutes);

        int hours = minutes / 60;
        int remainder = minutes % 60;

        return std::to_string(hours) +
            Locale::get(Locale::Key::h) +
            std::to_string(remainder) +
            Locale::get(Locale::Key::min);
    }

    inline int collectionCount(
        const PlayerData::Store& player,
        int gameId
    ) {
        int count = 0;

        for (const auto& c : player.collections) {
            if (std::find(
                c.games.begin(),
                c.games.end(),
                gameId
            ) != c.games.end()) {
                count++;
            }
        }

        return count;
    }

    inline void drawModal(
        Scene2D& scene,
        Renderer::Rectangle r,
        const char* title,
        const Design::Theme& theme
    ) {
        rectangle(
            scene,
            Design::expand(r, 4),
            theme.border
        );

        rectangle(scene, r, theme.sidebar);

        titleFont.draw(
            scene,
            title,
            r.x + 30,
            r.y + 65,
            theme.text,
            theme.sidebar,
            r.width - 60
        );
    }

    inline void drawRating(
        Scene2D& scene,
        const State& state,
        const Design::Theme& theme
    ) {
        Renderer::Rectangle r = {
            410, 290, 1100, 500
        };

        drawModal(
            scene,
            r,
            Locale::get(Locale::Key::My_rating_166),
            theme
        );

        std::string value =
            state.ratingValue == 0
                ? Locale::get(Locale::Key::Unrated)
                : std::to_string(
                    state.ratingValue
                ) + " / 10";

        titleFont.drawCentered(
            scene,
            value.c_str(),
            r.x,
            r.y + 165,
            r.width,
            theme.highlight,
            theme.sidebar
        );

        for (int i = 1; i <= 10; i++) {
            Renderer::Rectangle item = {
                r.x + 55 + (i - 1) * 100,
                r.y + 210,
                85,
                85
            };

            std::string number =
                std::to_string(i);

            HomeV1::drawButton(
                scene,
                item,
                number.c_str(),
                state.ratingValue == i,
                theme
            );
        }

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::D_pad_Adjust_X_Save),
            r.x,
            r.y + 380,
            r.width,
            theme.secondary,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::Square_Clear_O_Cancel),
            r.x,
            r.y + 425,
            r.width,
            theme.muted,
            theme.sidebar
        );
    }

    inline void drawPlaytime(
        Scene2D& scene,
        const State& state,
        const Design::Theme& theme
    ) {
        Renderer::Rectangle r = {
            460, 290, 1000, 500
        };

        drawModal(
            scene,
            r,
            Locale::get(Locale::Key::Play_time_170),
            theme
        );

        std::string value =
            formatTime(state.playtimeValue);

        titleFont.drawCentered(
            scene,
            value.c_str(),
            r.x,
            r.y + 195,
            r.width,
            theme.highlight,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::Left_right_15_minutes),
            r.x,
            r.y + 280,
            r.width,
            theme.text,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::Up_down_1_hour),
            r.x,
            r.y + 325,
            r.width,
            theme.text,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::X_Save_O_Cancel),
            r.x,
            r.y + 420,
            r.width,
            theme.secondary,
            theme.sidebar
        );
    }

    inline void drawCollections(
        Scene2D& scene,
        const State& state,
        const PlayerData::Store& player,
        const Design::Theme& theme
    ) {
        Renderer::Rectangle r = {
            410, 140, 1100, 800
        };

        drawModal(
            scene,
            r,
            Locale::get(Locale::Key::Game_collections),
            theme
        );

        if (player.collections.empty()) {
            regularFont.drawCentered(
                scene,
                Locale::get(Locale::Key::No_collections_yet),
                r.x,
                r.y + 280,
                r.width,
                theme.text,
                theme.sidebar
            );

            smallFont.drawCentered(
                scene,
                Locale::get(Locale::Key::Create_a_collection_in_the_main_menu),
                r.x,
                r.y + 335,
                r.width,
                theme.muted,
                theme.sidebar
            );
        }

        for (int i = 0; i < 7; i++) {
            int index =
                state.collectionScroll + i;

            if (index >= static_cast<int>(
                player.collections.size()
            ))
                break;

            const auto& c =
                player.collections[index];

            bool included =
                std::find(
                    c.games.begin(),
                    c.games.end(),
                    state.gameId
                ) != c.games.end();

            std::string label =
                std::string(
                    included ? "[X] " : "[ ] "
                ) + c.name;

            HomeV1::drawButton(
                scene,
                {
                    r.x + 30,
                    r.y + 110 + i * 78,
                    r.width - 60,
                    65
                },
                label.c_str(),
                index == state.collectionSelected,
                theme
            );
        }

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::X_Add_or_remove_O_Back),
            r.x,
            r.y + 750,
            r.width,
            theme.secondary,
            theme.sidebar
        );
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Catalog::Game& game,
        const Lib::Entry& entry,
        const PlayerData::Store& player,
        const Design::State& design
    ) {
        const auto& theme = design.colors();

        auto info = player.get(game.id);

        // Artwork.

        Renderer::Rectangle artwork = {
            1080, 40, 800, 450
        };

        rectangle(scene, artwork, theme.card);

        imageCache.draw(
            scene,
            assetRoot + game.image,
            artwork
        );

        // Cover.

        HomeV1::drawCover(
            scene,
            {40, 40, 300, 450},
            &game,
            false,
            theme,
            1.0f
        );

        // Title.

        auto titleLines = GamePage::wrapText(
            titleFont,
            game.name,
            660
        );

        for (size_t i = 0;
             i < titleLines.size() && i < 2;
             i++) {
            titleFont.draw(
                scene,
                titleLines[i].c_str(),
                380,
                95 + static_cast<int>(i) * 55,
                theme.text,
                theme.background,
                660
            );
        }

        char meta[96];

        std::snprintf(
            meta,
            sizeof(meta),
            "%d | RAWG: %.1f / 5",
            game.year,
            static_cast<double>(game.rating)
        );

        smallFont.draw(
            scene,
            meta,
            380, 205,
            theme.highlight,
            theme.background,
            660
        );

        std::string genres;

        for (const auto& genre : game.genres) {
            if (!genres.empty())
                genres += ", ";

            genres += genre;
        }

        smallFont.draw(
            scene,
            genres.c_str(),
            380, 245,
            theme.secondary,
            theme.background,
            660
        );

        std::string actions[ActionCount] = {
            GamePage::statusLabel(
                entry.status
            ),

            entry.favorite
                ? Locale::get(Locale::Key::In_favorites)
                : Locale::get(Locale::Key::Add_to_favorites),

            entry.rating > 0
                ? Locale::get(Locale::Key::Rating) +
                    std::to_string(entry.rating) +
                    "/10"
                : Locale::get(Locale::Key::Rate_game),

            formatTime(info.minutes),

            Locale::get(Locale::Key::Collections_181) +
                std::to_string(
                    collectionCount(
                        player, game.id
                    )
                ),

            entry.notes.empty()
                ? Locale::get(Locale::Key::Add_note)
                : Locale::get(Locale::Key::Edit_note)
        };

        for (int i = 0;
             i < ActionCount;
             i++) {
            int column = i % 2;
            int row = i / 2;

            HomeV1::drawButton(
                scene,
                {
                    380 + column * 340,
                    280 + row * 72,
                    320,
                    58
                },
                actions[i].c_str(),
                state.selected == i,
                theme
            );
        }

        // Description and notes.

        rectangle(
            scene,
            {40, 530, 1200, 440},
            theme.card
        );

        regularFont.draw(
            scene,
            state.showNotes
                ? Locale::get(Locale::Key::Personal_notes)
                : Locale::get(Locale::Key::About_the_game),
            70, 580,
            theme.text,
            theme.card,
            1120
        );

        const auto& lines =
            state.showNotes
                ? state.notes
                : state.description;

        int offset =
            state.showNotes
                ? state.noteScroll
                : state.descScroll;

        if (lines.empty()) {
            smallFont.draw(
                scene,
                state.showNotes
                    ? Locale::get(Locale::Key::No_notes_yet)
                    : Locale::get(Locale::Key::No_description),
                70, 650,
                theme.muted,
                theme.card,
                1120
            );
        }

        for (int i = 0;
             i < DESCRIPTION_LINES;
             i++) {
            int index = offset + i;

            if (index < 0 ||
                index >= static_cast<int>(
                    lines.size()
                ))
                break;

            smallFont.draw(
                scene,
                lines[index].c_str(),
                70,
                640 + i * 45,
                theme.text,
                theme.card,
                1120
            );
        }

        smallFont.draw(
            scene,
            Locale::get(Locale::Key::L1_R1_Scroll_Triangle_Notes),
            70, 940,
            theme.muted,
            theme.card,
            1120
        );

        // Personal statistics.

        rectangle(
            scene,
            {1270, 530, 610, 440},
            theme.card
        );

        regularFont.draw(
            scene,
            Locale::get(Locale::Key::My_activity),
            1300, 580,
            theme.text,
            theme.card,
            550
        );

        std::string stats[] = {
            Locale::get(Locale::Key::Play_time_170),

            formatTime(info.minutes),

            Locale::get(Locale::Key::Views) +
                std::to_string(info.views),

            Locale::get(Locale::Key::My_rating_190) +
                (
                    entry.rating > 0
                    ? std::to_string(entry.rating)
                        + "/10"
                    : std::string(Locale::get(Locale::Key::No))
                ),

            Locale::get(Locale::Key::Status) +
                std::string(
                    GamePage::statusLabel(
                        entry.status
                    )
                )
        };

        for (int i = 0; i < 5; i++) {
            smallFont.draw(
                scene,
                stats[i].c_str(),
                1300,
                640 + i * 58,
                i == 1
                    ? theme.highlight
                    : theme.secondary,
                theme.card,
                550
            );
        }

        // Footer.

        rectangle(
            scene,
            {0, 1000, 1920, 80},
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::X_Select_O_Back_D_pad_Navigate),
            0, 1050, 1920,
            theme.text,
            theme.sidebar
        );

        // Modal windows.

        if (state.ratingOpen) {
            drawRating(
                scene, state, theme
            );

        } else if (state.playtimeOpen) {
            drawPlaytime(
                scene, state, theme
            );

        } else if (state.collectionsOpen) {
            drawCollections(
                scene,
                state,
                player,
                theme
            );
        }
    }
}
