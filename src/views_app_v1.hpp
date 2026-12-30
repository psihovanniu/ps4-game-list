
#pragma once
#include "locales.hpp"

#include "app_v1.hpp"

namespace AppScreenV1 {

    inline void drawSidebar(
        Scene2D& scene,
        const AppV1::State& app,
        const Lib::Store& library,
        const Recommendations::Statistics& stats
    ) {

        const auto& theme =
            app.design.colors();

        const auto& layout =
            app.layout;

        rectangle(
            scene,
            layout.sidebar(),
            theme.sidebar
        );

        int width = layout.sidebarWidth();

        titleFont.drawCentered(
            scene,
            layout.collapsed ? "PS4" : "PS4 Library",
            0, 65, width,
            theme.text,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            "1.13",
            0, 105, width,
            theme.muted,
            theme.sidebar
        );

        const char* symbols[] = {
            "H",
            "C",
            "L",
            "F",
            "R",
            "P",
            "S"
        };

        for (int i = 0;
             i < Navigation::PageCount;
             i++) {

            auto r =
                layout.navigationItem(i);

            bool active =
                app.navigation.activePage == i;

            Color bg = active
                ? theme.accent
                : theme.sidebar;

            rectangle(scene, r, bg);

            if (active) {
                rectangle(
                    scene,
                    {r.x, r.y, 4, r.height},
                    theme.highlight
                );
            }

            if (layout.collapsed) {
                regularFont.drawCentered(
                    scene,
                    symbols[i],
                    r.x,
                    r.y + 45,
                    r.width,
                    theme.text,
                    bg
                );
            } else {
                smallFont.draw(
                    scene,
                    Navigation::pageName(i),
                    r.x + 22,
                    r.y + 45,
                    active
                        ? theme.text
                        : theme.secondary,
                    bg,
                    r.width - 44
                );
            }
        }

        ProfileV1::drawAvatar(
            scene,
            layout.avatar(),
            library.profile.avatar,
            theme
        );

        if (!layout.collapsed) {

            auto r = layout.profileText();

            std::string level =
                "LVL " +
                std::to_string(
                    app.currentLevel
                );

            smallFont.draw(
                scene,
                library.profile.name.c_str(),
                r.x,
                r.y + 25,
                theme.text,
                theme.sidebar,
                r.width
            );

            smallFont.draw(
                scene,
                level.c_str(),
                r.x,
                r.y + 55,
                theme.highlight,
                theme.sidebar,
                r.width
            );
        }
    }

    inline void drawFooter(
        Scene2D& scene,
        const AppV1::State& app,
        const char* controls
    ) {

        const auto& theme =
            app.design.colors();

        auto r = app.layout.footer();

        rectangle(
            scene,
            r,
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            controls,
            r.x,
            r.y + 50,
            r.width,
            theme.secondary,
            theme.sidebar
        );
    }

    inline void drawError(
        Scene2D& scene,
        const AppV1::State& app
    ) {

        const auto& theme =
            app.design.colors();

        Renderer::Rectangle r = {
            560, 370, 800, 340
        };

        rectangle(
            scene,
            Design::expand(r, 3),
            theme.border
        );

        rectangle(scene, r, theme.card);

        titleFont.drawCentered(
            scene,
            Locale::get(Locale::Key::Application_error),
            r.x,
            r.y + 80,
            r.width,
            theme.text,
            theme.card
        );

        smallFont.drawCentered(
            scene,
            app.error.c_str(),
            r.x + 20,
            r.y + 170,
            r.width - 40,
            theme.secondary,
            theme.card
        );
    }

    inline void draw(
        Scene2D& scene,
        const AppV1::State& app,
        const Catalog::Database& database,
        const Lib::Store& library,
        const Recommendations::Statistics& stats
    ) {

        const auto& theme =
            app.design.colors();

        scene.FrameBufferFill(
            theme.background
        );

        if (!app.ready) {
            drawError(scene, app);
            return;
        }

        // Full-screen game page.

        if (app.game.open) {

            const auto* game =
                app.index.find(
                    app.game.gameId
                );

            if (game) {

                GameScreenV1::draw(
                    scene,
                    app.game,
                    *game,
                    library.get(game->id),
                    app.player,
                    app.design
                );

                return;
            }
        }

        drawSidebar(
            scene,
            app,
            library,
            stats
        );

        switch (app.navigation.activePage) {

            case Navigation::Home:

                HomeV1::draw(
                    scene,
                    app.home,
                    app.layout,
                    app.design
                );

                drawFooter(
                    scene,
                    app,
                    Locale::get(Locale::Key::X_Select_L1_R1_Tabs_L3_Menu)
                );

                break;

            case Navigation::Catalog:

                drawFooter(
                    scene,
                    app,
                    Locale::get(Locale::Key::X_Open_Triangle_Search_Square_Filters)
                );

                CatalogScreenV1::draw(
                    scene,
                    app.catalog,
                    app.catalogScreen,
                    app.layout,
                    app.design,
                    database.count()
                );

                break;

            case Navigation::Library:

                LibraryV1::draw(
                    scene,
                    app.library,
                    library,
                    app.player,
                    app.layout,
                    app.design
                );

                break;

            case Navigation::Collections:

                CollectionsV1::draw(
                    scene,
                    app.collections,
                    app.player,
                    database,
                    app.layout,
                    app.design
                );

                break;

            case Navigation::History:

                HistoryV1::draw(
                    scene,
                    app.history,
                    database,
                    app.layout,
                    app.design
                );

                break;

            case Navigation::Profile:

                ProfileV1::drawHeader(
                    scene,
                    app.profile,
                    app.layout,
                    theme
                );

                if (
                    app.profile.section ==
                    ProfileV1::Overview
                ) {

                    ProfileV1::drawOverview(
                        scene,
                        app.profile,
                        library,
                        app.player,
                        stats,
                        app.layout,
                        app.design,
                        app.currentXP,
                        app.currentLevel
                    );

                    drawFooter(
                        scene,
                        app,
                        Locale::get(Locale::Key::X_Select_Triangle_Achievements)
                    );

                    if (app.profile.avatarOpen) {

                        ProfileV1::drawAvatarMenu(
                            scene,
                            app.profile,
                            theme
                        );
                    }

                } else {

                    TrophiesV1::draw(
                        scene,
                        app.trophies,
                        stats,
                        app.player,
                        app.layout,
                        app.design
                    );

                    break;
                }

                break;

            case Navigation::Settings:

                SettingsV1::draw(
                    scene,
                    app.settings,
                    library,
                    app.layout,
                    app.design
                );

                break;

            default:
                break;
        }
    }

}
