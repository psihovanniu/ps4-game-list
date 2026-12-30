#pragma once
#include "locales.hpp"

#include <algorithm>
#include <cmath>

#include "app_v1.hpp"
#include "input_navigation_v1.hpp"
#include "keyboard.hpp"

namespace InputCatalogV1 {

    inline void rebuild(
        AppV1::State& app,
        const Catalog::Database& database,
        const Lib::Store& library
    ) {

        app.catalog.rebuild(
            database,
            library,
            app.player,
            app.layout.columns()
        );

        app.design.changeSelection();
    }

    inline int changeYear(
        int value,
        int direction,
        int minimum,
        int maximum
    ) {

        if (minimum <= 0 ||
            maximum < minimum)
            return 0;

        if (value == 0) {

            return direction > 0
                ? minimum
                : maximum;
        }

        int next = value + direction;

        if (next < minimum ||
            next > maximum)
            return 0;

        return next;
    }

    inline bool changeFilter(
        CatalogV1::State& catalog,
        int direction
    ) {

        auto& f = catalog.filters;

        switch (catalog.filterSelected) {

            case 1:

                f.allGenres = !f.allGenres;
                break;

            case 2:

                f.yearFrom = changeYear(
                    f.yearFrom,
                    direction,
                    catalog.minYear,
                    catalog.maxYear
                );

                if (f.yearFrom > 0 &&
                    f.yearTo > 0 &&
                    f.yearFrom > f.yearTo) {

                    f.yearTo = f.yearFrom;
                }

                break;

            case 3:

                f.yearTo = changeYear(
                    f.yearTo,
                    direction,
                    catalog.minYear,
                    catalog.maxYear
                );

                if (f.yearFrom > 0 &&
                    f.yearTo > 0 &&
                    f.yearTo < f.yearFrom) {

                    f.yearFrom = f.yearTo;
                }

                break;

            case 4:

                f.minimumRating =
                    std::clamp(
                        f.minimumRating +
                        direction * 0.5f,
                        0.0f,
                        5.0f
                    );

                break;

            case 5:

                f.status =
                    (f.status + 1 +
                     direction + 6) % 6 - 1;

                break;

            case 6:

                f.horrorOnly = !f.horrorOnly;
                break;

            case 7:

                f.favoritesOnly =
                    !f.favoritesOnly;

                break;

            case 8:

                f.unratedOnly =
                    !f.unratedOnly;

                break;

            case 9:

                f.sort =
                    (f.sort + direction +
                     CatalogV1::SortCount)
                    % CatalogV1::SortCount;

                break;

            default:

                return false;
        }

        return true;
    }

    inline bool genres(
        AppV1::State& app,
        const Input::State& input
    ) {

        auto& catalog = app.catalog;
        auto& screen = app.catalogScreen;

        if (input.pressed(Input::B_O)) {

            screen.genreMenuOpen = false;

            return true;
        }

        int dy =
            InputNavigationV1::vertical(input);

        if (dy != 0) {

            screen.moveGenre(
                dy,
                static_cast<int>(
                    catalog.genres.size()
                )
            );

            return true;
        }

        if (input.pressed(Input::B_X)) {

            int index =
                screen.genreSelected;

            if (index >= 0 &&
                index < static_cast<int>(
                    catalog.genres.size()
                )) {

                catalog.filters.toggleGenre(
                    catalog.genres[index]
                );

                return true;
            }
        }

        return false;
    }

    inline bool filters(
        AppV1::State& app,
        const Input::State& input,
        const Catalog::Database& database,
        Lib::Store& library
    ) {

        auto& catalog = app.catalog;

        if (app.catalogScreen.genreMenuOpen)
            return genres(app, input);

        if (input.pressed(Input::B_O) ||
            input.pressed(Input::B_SQUARE)) {

            catalog.filterMenuOpen = false;

            rebuild(
                app, database, library
            );

            return true;
        }

        int dy =
            InputNavigationV1::vertical(input);

        if (dy != 0) {

            catalog.filterSelected =
                std::clamp(
                    catalog.filterSelected + dy,
                    0,
                    CatalogScreenV1::FILTER_COUNT - 1
                );

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        if (dx != 0) {

            return changeFilter(
                catalog, dx
            );
        }

        if (!input.pressed(Input::B_X))
            return false;

        switch (catalog.filterSelected) {

            case 0:

                app.catalogScreen.genreMenuOpen =
                    true;

                app.catalogScreen.updateGenres(
                    static_cast<int>(
                        catalog.genres.size()
                    )
                );

                return true;

            case 10:

                catalog.filters.reset();

                catalog.resetPosition();

                return true;

            case 11:

                catalog.filterMenuOpen = false;

                library.settings.catalogSort =
                    catalog.filters.sort;

                if (!library.save()) {

                    app.error =
                        Locale::get(Locale::Key::Settings_not_saved);
                }

                rebuild(
                    app, database, library
                );

                return true;

            default:

                return changeFilter(
                    catalog, 1
                );
        }
    }

    inline bool applySearch(
        AppV1::State& app,
        const std::string& value,
        const Catalog::Database& database,
        const Lib::Store& library
    ) {

        app.catalog.filters.query = value;

        app.catalog.games.clear();

        app.catalog.resetPosition();

        rebuild(
            app, database, library
        );

        return true;
    }

    inline bool update(
        AppV1::State& app,
        const Input::State& input,
        const Catalog::Database& database,
        Lib::Store& library,
        Keyboard::State& keyboard,
        int userId
    ) {

        auto& catalog = app.catalog;

        if (catalog.filterMenuOpen) {

            return filters(
                app,
                input,
                database,
                library
            );
        }

        if (input.pressed(
            Input::B_TRIANGLE
        )) {

            if (!keyboard.open(
                userId,
                Keyboard::Search,
                catalog.filters.query,
                0
            )) {

                app.error =
                    Locale::get(Locale::Key::Keyboard_unavailable);
            }

            return true;
        }

        if (input.pressed(
            Input::B_SQUARE
        )) {

            catalog.filterMenuOpen = true;

            catalog.filterSelected = 0;

            app.catalogScreen.genreMenuOpen =
                false;

            return true;
        }

        if (input.pressed(Input::B_O)) {

            catalog.filters.reset();

            catalog.games.clear();

            catalog.resetPosition();

            rebuild(
                app, database, library
            );

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        int dy =
            InputNavigationV1::vertical(input);

        bool changed = false;

        if (dx || dy) {

            changed =
                catalog.grid.move(dx, dy);

            if (changed)
                app.design.changeSelection();
        }

        if (input.pressed(Input::B_X)) {

            return app.openGame(
                catalog.current(),
                library
            );
        }

        return changed;
    }
}
