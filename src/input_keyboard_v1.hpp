
#pragma once
#include "locales.hpp"

#include <string>

#include "app_v1.hpp"
#include "keyboard.hpp"
#include "input_catalog_v1.hpp"
#include "input_game_v1.hpp"
#include "input_collections_v1.hpp"
#include "input_profile_v1.hpp"

namespace InputKeyboardV1 {

    inline bool validText(
        const std::string& value
    ) {

        auto decoded =
            Keyboard::toUtf16(value);

        for (char16_t ch : decoded) {

            if (ch == 0xFFFD)
                return false;

            if (ch < 32 &&
                ch != '\n' &&
                ch != '\r' &&
                ch != '\t')
                return false;
        }

        return true;
    }

    inline bool update(
        AppV1::State& app,
        InputCollectionsV1::State& collections,
        Keyboard::State& keyboard,
        const Catalog::Database& database,
        Lib::Store& library
    ) {

        if (!keyboard.active)
            return false;

        auto result = keyboard.update();

        if (result == Keyboard::Running)
            return false;

        auto purpose = keyboard.purpose;

        int gameId = keyboard.gameId;

        std::string value = keyboard.value;

        if (result == Keyboard::Failed) {

            app.error =
                Locale::get(Locale::Key::Keyboard_error) +
                std::to_string(
                    keyboard.lastError
                );

            collections.reset();
            keyboard.resetResult();

            return true;
        }

        if (result != Keyboard::Accepted) {

            collections.reset();
            keyboard.resetResult();

            return true;
        }

        if (!validText(value)) {

            app.error =
                Locale::get(Locale::Key::Encoding_error);

            collections.reset();
            keyboard.resetResult();

            return true;
        }

        switch (purpose) {

            case Keyboard::Search:

                InputCatalogV1::applySearch(
                    app,
                    value,
                    database,
                    library
                );

                break;

            case Keyboard::ProfileName:

                if (
                    collections.action !=
                    InputCollectionsV1::None
                ) {

                    InputCollectionsV1::applyName(
                        app,
                        collections,
                        database,
                        value
                    );

                } else {

                    InputProfileV1::applyName(
                        app,
                        library,
                        value
                    );
                }

                break;

            case Keyboard::GameNotes:

                InputGameV1::applyNotes(
                    app,
                    library,
                    gameId,
                    value
                );

                break;

            default:

                break;
        }

        collections.reset();

        keyboard.resetResult();

        app.design.changeSelection();

        return true;
    }

    inline bool selfTest() {

        const std::string samples[] = {

            "Resident Evil",
            "Silent Hill",
            "Привет",
            "Хорроры",
            "Моя коллекция",
            "Fatal Frame 5"
        };

        for (const auto& sample : samples) {

            auto encoded =
                Keyboard::toUtf16(sample);

            auto decoded =
                Keyboard::toUtf8(
                    encoded.c_str(),
                    encoded.size() + 1
                );

            if (decoded != sample)
                return false;

            if (!validText(decoded))
                return false;
        }

        return true;
    }
}
