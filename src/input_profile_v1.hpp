#pragma once
#include "locales.hpp"

#include <algorithm>
#include <string>

#include "app_v1.hpp"
#include "input_navigation_v1.hpp"
#include "keyboard.hpp"

namespace InputProfileV1 {

    inline bool applyName(
        AppV1::State& app,
        Lib::Store& library,
        const std::string& value
    ) {

        std::string name = value;

        auto first =
            name.find_first_not_of(" \t\r\n");

        auto last =
            name.find_last_not_of(" \t\r\n");

        if (first == std::string::npos) {

            name = Locale::get(Locale::Key::Player);

        } else {

            name = name.substr(
                first,
                last - first + 1
            );
        }

        if (name.size() > 128) {

            app.error =
                Locale::get(Locale::Key::Name_too_long);

            return false;
        }

        auto previous = library.profile;

        library.profile.name = name;

        if (!library.save()) {

            library.profile = previous;

            app.error =
                Locale::get(Locale::Key::Name_not_saved);

            return false;
        }

        app.error.clear();

        app.player.record(
            0, "profile_name"
        );

        app.savePlayer();

        return true;
    }

    inline bool avatar(
        AppV1::State& app,
        const Input::State& input,
        Lib::Store& library
    ) {

        auto& profile = app.profile;

        if (input.pressed(Input::B_O)) {

            profile.avatarOpen = false;

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        int dy =
            InputNavigationV1::vertical(input);

        if (dx || dy) {

            profile.moveAvatar(dx, dy);

            app.design.changeSelection();

            return true;
        }

        if (input.pressed(Input::B_X)) {

            int previous =
                library.profile.avatar;

            library.profile.avatar =
                std::clamp(
                    profile.avatarSelected,
                    0, 7
                );

            if (!library.save()) {

                library.profile.avatar =
                    previous;

                app.error =
                    Locale::get(Locale::Key::Avatar_not_saved);

                return true;
            }

            profile.avatarOpen = false;

            app.error.clear();

            app.player.record(
                0, "profile_avatar"
            );

            app.savePlayer();

            return true;
        }

        return false;
    }

    inline bool trophies(
        AppV1::State& app,
        const Input::State& input,
        const Recommendations::Statistics& stats
    ) {

        if (input.pressed(Input::B_O) ||
            input.pressed(Input::B_TRIANGLE)) {

            app.profile.section =
                ProfileV1::Overview;

            app.design.changePage();

            return true;
        }

        if (input.pressed(Input::B_SQUARE)) {

            app.trophies.nextFilter(stats);

            app.design.changeSelection();

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        int dy =
            InputNavigationV1::vertical(input);

        if (dx || dy) {

            app.trophies.move(
                dx + dy * 2
            );

            app.design.changeSelection();

            return true;
        }

        return false;
    }

    inline bool update(
        AppV1::State& app,
        const Input::State& input,
        Lib::Store& library,
        const Recommendations::Statistics& stats,
        Keyboard::State& keyboard,
        int userId
    ) {

        auto& profile = app.profile;

        if (profile.avatarOpen) {

            return avatar(
                app,
                input,
                library
            );
        }

        if (profile.section ==
            ProfileV1::Trophies) {

            return trophies(
                app,
                input,
                stats
            );
        }

        if (input.pressed(
            Input::B_TRIANGLE
        )) {

            profile.section =
                ProfileV1::Trophies;

            app.trophies.rebuild(stats);

            app.design.changePage();

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        int dy =
            InputNavigationV1::vertical(input);

        if (dx || dy) {

            profile.move(
                dx != 0 ? dx : dy
            );

            app.design.changeSelection();

            return true;
        }

        if (!input.pressed(Input::B_X))
            return false;

        if (profile.selected == 0) {

            if (!keyboard.open(
                userId,
                Keyboard::ProfileName,
                library.profile.name,
                0
            )) {

                app.error =
                    Locale::get(Locale::Key::Keyboard_unavailable);
            }

            return true;
        }

        if (profile.selected == 1) {

            profile.avatarSelected =
                std::clamp(
                    library.profile.avatar,
                    0, 7
                );

            profile.avatarOpen = true;

            app.design.changeSelection();

            return true;
        }

        return false;
    }
}
