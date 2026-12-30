#pragma once
#include "locales.hpp"

#include "app_v1.hpp"
#include "views_app_v1.hpp"

#include "input_navigation_v1.hpp"
#include "input_catalog_v1.hpp"
#include "input_game_v1.hpp"
#include "input_collections_v1.hpp"
#include "input_profile_v1.hpp"
#include "input_settings_v1.hpp"
#include "input_keyboard_v1.hpp"

#include "restore_v1.hpp"
#include "progression_v1.hpp"

namespace RuntimeV1 {

    struct State {

        AppV1::State app;

        InputCollectionsV1::State collections;
        InputSettingsV1::State settings;

        ProgressionV1::State progression;

        Achievements::Store achievements;
        Notifications::State notifications;

        Recommendations::Statistics stats;

        bool ready = false;

        bool init(
            const Catalog::Database& database,
            Lib::Store& library
        ) {

            ready = false;

            if (!achievements.load(
                "/data/gamelist/achievements.json"
            )) {

                notifications.push(Notifications::Error,
                    Locale::get(Locale::Key::Achievement_error), Locale::get(Locale::Key::Read_only_progress));
            }

            if (!progression.load()) {
                notifications.push(Notifications::Error,
                    Locale::get(Locale::Key::XP_load_error), Locale::get(Locale::Key::XP_paused));
            }

            stats = Recommendations::calculate(
                database,
                library
            );

            if (!app.init(
                database,
                library,
                stats
            )) {

                return false;
            }

            ready = true;

            return true;
        }

        bool updateInput(
            const Input::State& input,
            const Catalog::Database& database,
            Lib::Store& library,
            Keyboard::State& keyboard,
            Images::Cache& cache,
            int userId
        ) {

            if (!ready || !app.ready)
                return false;

            if (keyboard.active) {

                return InputKeyboardV1::update(
                    app,
                    collections,
                    keyboard,
                    database,
                    library
                );
            }

            if (app.game.open) {

                return InputGameV1::update(
                    app,
                    input,
                    database,
                    library,
                    stats,
                    keyboard,
                    userId
                );
            }

            if (InputNavigationV1::global(
                app,
                input,
                database,
                library,
                stats
            )) {

                return true;
            }

            switch (app.navigation.activePage) {

                case Navigation::Home:

                    return InputNavigationV1::home(
                        app,
                        input,
                        library
                    );

                case Navigation::Catalog:

                    return InputCatalogV1::update(
                        app,
                        input,
                        database,
                        library,
                        keyboard,
                        userId
                    );

                case Navigation::Library:

                    return InputNavigationV1::library(
                        app,
                        input,
                        database,
                        library
                    );

                case Navigation::Collections:

                    return InputCollectionsV1::update(
                        app,
                        collections,
                        input,
                        database,
                        library,
                        keyboard,
                        userId
                    );

                case Navigation::History:

                    return InputNavigationV1::history(
                        app,
                        input,
                        database,
                        library
                    );

                case Navigation::Profile:

                    return InputProfileV1::update(
                        app,
                        input,
                        library,
                        stats,
                        keyboard,
                        userId
                    );

                case Navigation::Settings:

                    return InputSettingsV1::update(
                        app,
                        settings,
                        input,
                        library,
                        cache
                    );
            }

            return false;
        }

        bool updateAnimations() {

            bool changed =
                app.updateAnimations();

            bool notificationChanged =
                notifications.update();

            return changed ||
                notificationChanged;
        }

        void draw(
            Scene2D& scene,
            const Catalog::Database& database,
            const Lib::Store& library
        ) {

            AppScreenV1::draw(
                scene,
                app,
                database,
                library,
                stats
            );

            if (
                app.navigation.activePage ==
                    Navigation::Settings &&
                !app.game.open
            ) {

                InputSettingsV1::drawSlots(
                    scene,
                    app,
                    settings
                );
            }

            notifications.draw(scene);
        }
    };
}
