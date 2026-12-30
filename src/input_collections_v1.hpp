#pragma once
#include "locales.hpp"

#include <algorithm>
#include <string>

#include "app_v1.hpp"
#include "input_navigation_v1.hpp"
#include "keyboard.hpp"

namespace InputCollectionsV1 {

    enum KeyboardAction {

        None = 0,
        Create,
        Rename
    };

    struct State {

        KeyboardAction action = None;

        int collectionId = 0;

        void reset() {

            action = None;
            collectionId = 0;
        }
    };

    inline std::string cleanName(
        const std::string& value
    ) {

        auto first =
            value.find_first_not_of(
                " \t\r\n"
            );

        if (first == std::string::npos)
            return "";

        auto last =
            value.find_last_not_of(
                " \t\r\n"
            );

        return value.substr(
            first,
            last - first + 1
        );
    }

    inline void rebuild(
        AppV1::State& app,
        const Catalog::Database& database
    ) {

        app.collections.rebuild(
            app.player,
            database,
            app.layout.columns()
        );

        app.design.changeSelection();
    }

    inline bool save(
        AppV1::State& app,
        const std::string& previous
    ) {

        if (app.savePlayer())
            return true;

        app.player.decode(previous);

        return false;
    }

    inline bool openKeyboard(
        AppV1::State& app,
        State& state,
        Keyboard::State& keyboard,
        int userId,
        KeyboardAction action,
        int id = 0
    ) {

        std::string initial;

        if (action == Rename) {

            const auto* collection =
                CollectionsV1::find(
                    app.player, id
                );

            if (!collection)
                return false;

            initial = collection->name;
        }

        if (!keyboard.open(
            userId,
            Keyboard::ProfileName,
            initial,
            0
        )) {

            app.error =
                Locale::get(Locale::Key::Keyboard_unavailable);

            state.reset();

            return false;
        }

        state.action = action;
        state.collectionId = id;

        return true;
    }

    inline bool applyName(
        AppV1::State& app,
        State& state,
        const Catalog::Database& database,
        const std::string& value
    ) {

        auto action = state.action;

        int id = state.collectionId;

        state.reset();

        if (action == None)
            return false;

        std::string name =
            cleanName(value);

        if (name.empty() ||
            name.size() > 256) {

            app.error =
                Locale::get(Locale::Key::Invalid_name);

            return false;
        }

        auto previous =
            app.player.encode();

        if (action == Create) {

            int created =
                app.player.createCollection(
                    name
                );

            if (created <= 0) {

                app.error =
                    Locale::get(Locale::Key::Cannot_create_collection);

                return false;
            }

        } else if (action == Rename) {

            if (!app.player.renameCollection(
                id, name
            )) {

                app.error =
                    Locale::get(Locale::Key::Cannot_rename);

                return false;
            }

            app.player.record(
                0,
                "collection_renamed"
            );
        }

        if (!save(app, previous)) {

            rebuild(app, database);

            return false;
        }

        rebuild(app, database);

        if (action == Create) {

            app.collections.selected =
                static_cast<int>(
                    app.player.collections.size()
                );

            app.collections.updateScroll(
                app.collections.selected
            );
        }

        return true;
    }

    inline bool deleteCollection(
        AppV1::State& app,
        const Catalog::Database& database
    ) {

        int id =
            app.collections.currentId(
                app.player
            );

        app.collections.confirmDelete =
            false;

        if (id <= 0)
            return false;

        auto previous =
            app.player.encode();

        if (!app.player.deleteCollection(id))
            return false;

        app.player.record(
            0,
            "collection_deleted"
        );

        bool ok = save(app, previous);

        rebuild(app, database);

        return ok;
    }

    inline bool removeGame(
        AppV1::State& app,
        const Catalog::Database& database
    ) {

        const auto* game =
            app.collections.currentGame();

        if (!game)
            return false;

        int id = game->id;

        auto previous =
            app.player.encode();

        auto* collection =
            app.player.findCollection(
                app.collections.openedId
            );

        if (!collection)
            return false;

        auto it = std::find(
            collection->games.begin(),
            collection->games.end(),
            id
        );

        if (it == collection->games.end())
            return false;

        collection->games.erase(it);

        app.player.record(
            id,
            "collection_changed"
        );

        bool ok = save(app, previous);

        rebuild(app, database);

        return ok;
    }

    inline bool update(
        AppV1::State& app,
        State& state,
        const Input::State& input,
        const Catalog::Database& database,
        const Lib::Store& library,
        Keyboard::State& keyboard,
        int userId
    ) {

        auto& view = app.collections;

        if (view.confirmDelete) {

            if (input.pressed(Input::B_O)) {

                view.confirmDelete = false;

                return true;
            }

            if (input.pressed(Input::B_X)) {

                deleteCollection(
                    app, database
                );

                return true;
            }

            return false;
        }

        if (view.openedId > 0) {

            if (input.pressed(Input::B_O)) {

                view.close();

                rebuild(app, database);

                return true;
            }

            if (input.pressed(
                Input::B_SQUARE
            )) {

                removeGame(
                    app, database
                );

                return true;
            }

            int dx =
                InputNavigationV1::horizontal(
                    input
                );

            int dy =
                InputNavigationV1::vertical(
                    input
                );

            bool changed = false;

            if (dx || dy) {

                changed =
                    view.grid.move(dx, dy);

                if (changed)
                    app.design.changeSelection();
            }

            if (input.pressed(Input::B_X)) {

                return app.openGame(
                    view.currentGame(),
                    library
                );
            }

            return changed;
        }

        int count = static_cast<int>(
            app.player.collections.size()
        );

        int dy =
            InputNavigationV1::vertical(input);

        if (dy) {

            view.move(dy, count);

            app.design.changeSelection();

            return true;
        }

        int id = view.currentId(
            app.player
        );

        if (input.pressed(
            Input::B_TRIANGLE
        )) {

            if (id > 0) {

                openKeyboard(
                    app,
                    state,
                    keyboard,
                    userId,
                    Rename,
                    id
                );
            }

            return true;
        }

        if (input.pressed(
            Input::B_SQUARE
        )) {

            if (id > 0)
                view.confirmDelete = true;

            return true;
        }

        if (input.pressed(Input::B_X)) {

            if (view.selected == 0) {

                openKeyboard(
                    app,
                    state,
                    keyboard,
                    userId,
                    Create
                );

                return true;
            }

            return view.open(
                id,
                app.player,
                database,
                app.layout.columns()
            );
        }

        return false;
    }
}
