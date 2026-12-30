#pragma once
#include "locales.hpp"

#include "app_v1.hpp"
#include "input.hpp"

namespace InputNavigationV1 {

    inline int horizontal(
        const Input::State& input
    ) {

        return
            int(input.repeat(Input::B_RIGHT)) -
            int(input.repeat(Input::B_LEFT));
    }

    inline int vertical(
        const Input::State& input
    ) {

        return
            int(input.repeat(Input::B_DOWN)) -
            int(input.repeat(Input::B_UP));
    }

    inline bool home(
        AppV1::State& app,
        const Input::State& input,
        const Lib::Store& library
    ) {

        int dx = horizontal(input);
        int dy = vertical(input);

        bool changed = false;

        if (dx || dy) {

            changed = app.home.move(dx, dy);

            if (changed)
                app.design.changeSelection();
        }

        if (input.pressed(Input::B_X)) {

            switch (app.home.selected) {

                case 1:

                    return app.openGame(
                        app.recommendations.randomGame(),
                        library
                    );

                case 2:

                    app.home.toggleSection();

                    app.design.changeSelection();

                    return true;

                default:

                    return app.openGame(
                        app.home.current(),
                        library
                    );
            }
        }

        return changed;
    }

    inline bool library(
        AppV1::State& app,
        const Input::State& input,
        const Catalog::Database& database,
        Lib::Store& store
    ) {

        auto& state = app.library;

        if (input.pressed(
            Input::B_TRIANGLE
        )) {

            state.nextCategory();

            state.rebuild(
                database,
                store,
                app.player,
                app.layout.columns()
            );

            app.design.changeSelection();

            return true;
        }

        if (input.pressed(
            Input::B_SQUARE
        )) {

            state.nextSort();

            store.settings.librarySort =
                state.sort;

            if (!store.save()) {

                app.error =
                    Locale::get(Locale::Key::Settings_not_saved);
            }

            state.rebuild(
                database,
                store,
                app.player,
                app.layout.columns()
            );

            return true;
        }

        int dx = horizontal(input);
        int dy = vertical(input);

        bool changed = false;

        if (dx || dy) {

            changed = state.grid.move(dx, dy);

            if (changed)
                app.design.changeSelection();
        }

        if (input.pressed(Input::B_X)) {

            return app.openGame(
                state.current(),
                store
            );
        }

        return changed;
    }

    inline bool history(
        AppV1::State& app,
        const Input::State& input,
        const Catalog::Database& database,
        const Lib::Store& store
    ) {

        auto& state = app.history;

        if (input.pressed(
            Input::B_SQUARE
        )) {

            state.changeSection(
                1,
                app.player,
                store,
                database
            );

            app.design.changeSelection();

            return true;
        }

        int dy = vertical(input);

        if (dy) {

            state.move(dy);

            app.design.changeSelection();

            return true;
        }

        if (input.pressed(Input::B_X)) {

            int id = state.currentGameId();

            if (id <= 0)
                return false;

            return app.openGame(
                app.index.find(id),
                store
            );
        }

        return false;
    }

    inline bool modalOpen(
        const AppV1::State& app
    ) {

        if (app.game.open)
            return true;

        switch (
            app.navigation.activePage
        ) {

            case Navigation::Catalog:

                return
                    app.catalog.filterMenuOpen ||
                    app.catalogScreen.genreMenuOpen;

            case Navigation::Collections:

                return
                    app.collections.confirmDelete;

            case Navigation::Profile:

                return
                    app.profile.avatarOpen;

            case Navigation::Settings:

                return
                    app.settings.confirmation >= 0;

            default:

                return false;
        }
    }

    inline bool global(
        AppV1::State& app,
        const Input::State& input,
        const Catalog::Database& database,
        const Lib::Store& store,
        const Recommendations::Statistics& stats
    ) {

        if (!app.ready ||
            modalOpen(app))
            return false;

        if (input.pressed(Input::B_L3)) {

            app.toggleSidebar(
                database,
                store,
                stats
            );

            return true;
        }

        int direction = 0;

        if (input.pressed(Input::B_L1))
            direction = -1;

        if (input.pressed(Input::B_R1))
            direction = 1;

        if (direction == 0)
            return false;

        return app.changePage(direction);
    }
}
