#pragma once
#include "locales.hpp"

#include "player_data.hpp"
#include "design.hpp"
#include "navigation.hpp"
#include "catalog_index.hpp"
#include "catalog_v1.hpp"
#include "recommendations_v1.hpp"
#include "backup_v1.hpp"

#include "views_home_v1.hpp"
#include "views_catalog_v1.hpp"
#include "views_game_v1.hpp"
#include "views_collections_v1.hpp"
#include "views_history_v1.hpp"
#include "views_library_v1.hpp"
#include "views_profile_v1.hpp"
#include "views_trophies_v1.hpp"
#include "views_settings_v1.hpp"

namespace AppV1 {

    struct State {

        PlayerData::Store player;

        BackupV1::Store backups;

        Design::State design;

        Navigation::State navigation;
        Navigation::Layout layout;

        CatalogIndex::Index index;

        RecommendationsV1::Engine recommendations;

        HomeV1::State home;

        CatalogV1::State catalog;
        CatalogScreenV1::State catalogScreen;

        LibraryV1::State library;

        GameScreenV1::State game;

        CollectionsV1::State collections;

        HistoryV1::State history;

        ProfileV1::State profile;

        TrophiesV1::State trophies;

        SettingsV1::State settings;

        bool ready = false;
        bool playerReady = false;

        int currentXP = 0;
        int currentLevel = 1;

        std::string error;

        void applyAnimationSettings(
            const Lib::Store& store
        ) {

            design.animations =
                store.settings.animations &&
                !store.settings.performanceMode;

            if (!design.animations) {

                design.selection.reset(1.0f);

                design.pageTransition.reset(1.0f);

                design.sidebarTransition.reset(1.0f);
            }
        }

        void refreshHome(
            const Catalog::Database& database,
            const Lib::Store& store
        ) {

            home.rebuild(
                database,
                store,
                player
            );

            home.featured =
                recommendations.featured();

            home.recommended =
                recommendations.recommend(8);

            if (home.featured) {

                auto& items =
                    home.recommended;

                items.erase(
                    std::remove(
                        items.begin(),
                        items.end(),
                        home.featured
                    ),
                    items.end()
                );
            }

            if (home.recommended.size() > 7)
                home.recommended.resize(7);

            home.updateSelection();
        }

        void refresh(
            const Catalog::Database& database,
            const Lib::Store& store,
            const Recommendations::Statistics& stats
        ) {

            applyAnimationSettings(store);

            recommendations.rebuild(
                database,
                store,
                player
            );

            refreshHome(database, store);

            catalog.rebuild(
                database,
                store,
                player,
                layout.columns()
            );

            library.rebuild(
                database,
                store,
                player,
                layout.columns()
            );

            collections.rebuild(
                player,
                database,
                layout.columns()
            );

            history.rebuild(
                player,
                store,
                database
            );

            trophies.rebuild(stats);
        }

        bool init(
            const Catalog::Database& database,
            const Lib::Store& store,
            const Recommendations::Statistics& stats
        ) {

            error.clear();

            ready = false;

            if (!index.rebuild(database)) {

                error =
                    Locale::get(Locale::Key::Catalog_index_error);

                return false;
            }

            playerReady = player.load(
                "/data/gamelist/player_data.json"
            );

            // Keep the catalog available when the optional player store fails.
            // savePlayer() still blocks writes until a successful load.
            design.theme = std::clamp(
                store.settings.theme,
                0,
                Design::THEME_COUNT - 1
            );

            applyAnimationSettings(store);

            design.selection.reset(1.0f);
            design.pageTransition.reset(1.0f);
            design.sidebarTransition.reset(1.0f);

            catalog.init(database);

            refresh(
                database,
                store,
                stats
            );

            ready = true;

            return true;
        }

        bool savePlayer() {

            if (!playerReady) {

                error =
                    Locale::get(Locale::Key::Player_data_unavailable);

                return false;
            }

            if (!player.save()) {

                error =
                    Locale::get(Locale::Key::Could_not_save_progress);

                return false;
            }

            error.clear();

            return true;
        }

        bool openGame(
            const Catalog::Game* item,
            const Lib::Store& store
        ) {

            if (!ready || !item)
                return false;

            game.enter(
                *item,
                store.get(item->id),
                navigation.activePage
            );

            if (playerReady) {
                player.viewed(item->id);
                player.record(item->id, "viewed");
                savePlayer();
            }

            design.changePage();

            return true;
        }

        void closeGame(
            const Catalog::Database& database,
            const Lib::Store& store,
            const Recommendations::Statistics& stats
        ) {

            game.reset();

            refresh(
                database,
                store,
                stats
            );

            design.changePage();
        }

        bool changePage(int direction) {

            if (!navigation.nextPage(direction))
                return false;

            design.changePage();

            return true;
        }

        void toggleSidebar(
            const Catalog::Database& database,
            const Lib::Store& store,
            const Recommendations::Statistics& stats
        ) {

            navigation.toggleSidebar();

            layout.collapsed =
                navigation.sidebarCollapsed;

            refresh(
                database,
                store,
                stats
            );

            design.changePage();
        }

        bool updateAnimations() {

            return design.update();
        }
    };
}
