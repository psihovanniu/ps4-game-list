#pragma once
#include "locales.hpp"

#include <algorithm>
#include <string>

#include "app_v1.hpp"
#include "input_navigation_v1.hpp"
#include "keyboard.hpp"

namespace InputGameV1 {

    inline bool saveLibrary(
        AppV1::State& app,
        Lib::Store& library
    ) {

        if (!library.save()) {

            app.error =
                Locale::get(Locale::Key::Library_not_saved);

            return false;
        }

        app.error.clear();

        return true;
    }

    inline bool saveActivity(
        AppV1::State& app,
        int gameId,
        const std::string& action
    ) {

        app.player.record(
            gameId,
            action
        );

        return app.savePlayer();
    }

    inline bool rating(
        AppV1::State& app,
        const Input::State& input,
        Lib::Store& library
    ) {

        auto& state = app.game;

        if (input.pressed(Input::B_O)) {

            state.ratingOpen = false;

            return true;
        }

        if (input.pressed(Input::B_SQUARE)) {

            state.ratingValue = 0;

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        if (dx) {

            state.ratingValue =
                std::clamp(
                    state.ratingValue + dx,
                    0, 10
                );

            return true;
        }

        if (input.pressed(Input::B_X)) {

            int id = state.gameId;

            auto previous = library.entries;

            library.setRating(
                id,
                state.ratingValue
            );

            library.removeEmpty(id);

            if (!saveLibrary(app, library)) {

                library.entries.swap(previous);

                return true;
            }

            saveActivity(
                app, id, "rating"
            );

            state.ratingOpen = false;

            return true;
        }

        return false;
    }

    inline bool playtime(
        AppV1::State& app,
        const Input::State& input
    ) {

        auto& state = app.game;

        if (input.pressed(Input::B_O)) {

            state.playtimeOpen = false;

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        int dy =
            InputNavigationV1::vertical(input);

        if (dx || dy) {

            state.playtimeValue =
                std::clamp(

                    state.playtimeValue +
                    dx * 15 - dy * 60,

                    0,
                    6000000
                );

            return true;
        }

        if (input.pressed(Input::B_X)) {

            auto previous =
                app.player.encode();

            app.player.setMinutes(
                state.gameId,
                state.playtimeValue
            );

            if (!app.savePlayer()) {

                app.player.decode(previous);

                return true;
            }

            state.playtimeOpen = false;

            return true;
        }

        return false;
    }

    inline bool collections(
        AppV1::State& app,
        const Input::State& input
    ) {

        auto& state = app.game;

        if (input.pressed(Input::B_O)) {

            state.collectionsOpen = false;

            return true;
        }

        int count = static_cast<int>(
            app.player.collections.size()
        );

        int dy =
            InputNavigationV1::vertical(input);

        if (dy) {

            state.moveCollection(
                dy, count
            );

            return true;
        }

        if (input.pressed(Input::B_X)) {

            int index =
                state.collectionSelected;

            if (index < 0 ||
                index >= count)
                return false;

            int collectionId =
                app.player.collections[
                    index
                ].id;

            auto previous =
                app.player.encode();

            if (!app.player.toggleCollectionGame(
                collectionId,
                state.gameId
            )) {

                app.error =
                    Locale::get(Locale::Key::Collection_error);

                return true;
            }

            app.player.record(
                state.gameId,
                "collection_changed"
            );

            if (!app.savePlayer()) {

                app.player.decode(previous);
            }

            return true;
        }

        return false;
    }

    inline bool applyNotes(
        AppV1::State& app,
        Lib::Store& library,
        int gameId,
        const std::string& value
    ) {

        if (!app.index.find(gameId))
            return false;

        auto previous = library.entries;

        library.setNotes(
            gameId,
            value
        );

        library.removeEmpty(gameId);

        if (!saveLibrary(app, library)) {

            library.entries.swap(previous);

            return false;
        }

        if (app.game.open &&
            app.game.gameId == gameId) {

            app.game.refreshNotes(value);

            app.game.showNotes = true;
        }

        saveActivity(
            app,
            gameId,
            "notes"
        );

        return true;
    }

    inline bool activate(
        AppV1::State& app,
        Lib::Store& library,
        Keyboard::State& keyboard,
        int userId
    ) {

        auto& state = app.game;

        int id = state.gameId;

        if (!app.index.find(id))
            return false;

        auto entry = library.get(id);

        switch (state.selected) {

            case GameScreenV1::Status: {

                int next =
                    GamePage::nextStatus(
                        entry.status
                    );

                auto previous =
                    library.entries;

                library.setStatus(
                    id,
                    static_cast<Lib::Status>(
                        next
                    )
                );

                library.removeEmpty(id);

                if (!saveLibrary(
                    app, library
                )) {

                    library.entries.swap(
                        previous
                    );

                    return true;
                }

                if (next == 3 &&
                    entry.status != 3) {

                    app.player.completed(id);

                    app.savePlayer();

                } else {

                    saveActivity(
                        app, id, "status"
                    );
                }

                return true;
            }

            case GameScreenV1::Favorite: {

                auto previous =
                    library.entries;

                library.toggleFavorite(id);

                library.removeEmpty(id);

                if (!saveLibrary(
                    app, library
                )) {

                    library.entries.swap(
                        previous
                    );

                    return true;
                }

                saveActivity(
                    app, id, "favorite"
                );

                return true;
            }

            case GameScreenV1::Rating:

                state.ratingValue =
                    entry.rating;

                state.ratingOpen = true;

                return true;

            case GameScreenV1::Playtime:

                state.playtimeValue =
                    app.player.get(id).minutes;

                state.playtimeOpen = true;

                return true;

            case GameScreenV1::Collections:

                state.collectionSelected = 0;
                state.collectionScroll = 0;

                state.collectionsOpen = true;

                return true;

            case GameScreenV1::Notes:

                if (!keyboard.open(
                    userId,
                    Keyboard::GameNotes,
                    entry.notes,
                    id
                )) {

                    app.error =
                        Locale::get(Locale::Key::Keyboard_unavailable_41);
                }

                return true;
        }

        return false;
    }

    inline bool update(
        AppV1::State& app,
        const Input::State& input,
        const Catalog::Database& database,
        Lib::Store& library,
        const Recommendations::Statistics& stats,
        Keyboard::State& keyboard,
        int userId
    ) {

        auto& state = app.game;

        if (!state.open)
            return false;

        if (state.ratingOpen) {

            return rating(
                app,
                input,
                library
            );
        }

        if (state.playtimeOpen) {

            return playtime(
                app,
                input
            );
        }

        if (state.collectionsOpen) {

            return collections(
                app,
                input
            );
        }

        if (input.pressed(Input::B_O)) {

            app.closeGame(
                database,
                library,
                stats
            );

            return true;
        }

        if (input.pressed(
            Input::B_TRIANGLE
        )) {

            state.showNotes =
                !state.showNotes;

            return true;
        }

        if (input.repeat(Input::B_L1)) {

            state.scrollText(-1);

            return true;
        }

        if (input.repeat(Input::B_R1)) {

            state.scrollText(1);

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        int dy =
            InputNavigationV1::vertical(input);

        bool changed = false;

        if (dx || dy) {

            changed = state.move(dx, dy);

            if (changed)
                app.design.changeSelection();
        }

        if (input.pressed(Input::B_X)) {

            return activate(
                app,
                library,
                keyboard,
                userId
            );
        }

        return changed;
    }
}
