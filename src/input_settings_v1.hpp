#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "app_v1.hpp"
#include "input_navigation_v1.hpp"

namespace InputSettingsV1 {

    struct State {

        bool slotsOpen = false;

        int slotAction = -1;
        int selectedSlot = 0;

        bool restoreReady = false;

        BackupV1::Json pending;

        std::vector<BackupV1::Slot> slots;

        void closeSlots() {

            slotsOpen = false;
            slotAction = -1;
        }

        void clearPending() {

            restoreReady = false;
            pending = BackupV1::Json();
        }
    };

    inline void message(
        AppV1::State& app,
        const std::string& value
    ) {

        app.settings.message = value;
    }

    inline bool saveSettings(
        AppV1::State& app,
        Lib::Store& library
    ) {

        if (!library.save()) {

            message(
                app,
                "Ошибка сохранения настроек"
            );

            return false;
        }

        message(
            app,
            "Настройки сохранены"
        );

        return true;
    }

    inline void openSlots(
        AppV1::State& app,
        State& state,
        int action
    ) {

        state.slots =
            app.backups.list();

        state.selectedSlot = 0;
        state.slotAction = action;
        state.slotsOpen = true;

        app.settings.confirm(action);
    }

    inline bool updateSlots(
        AppV1::State& app,
        State& state,
        const Input::State& input,
        Lib::Store& library
    ) {

        if (input.pressed(Input::B_O)) {

            state.closeSlots();
            app.settings.cancel();

            return true;
        }

        int dy =
            InputNavigationV1::vertical(input);

        if (dy) {

            state.selectedSlot =
                std::clamp(
                    state.selectedSlot + dy,
                    0,
                    BackupV1::SLOT_COUNT - 1
                );

            return true;
        }

        if (!input.pressed(Input::B_X))
            return false;

        int id = state.selectedSlot;

        if (
            state.slotAction ==
            SettingsV1::CreateBackup
        ) {

            bool ok = app.backups.create(
                id,
                library,
                app.player
            );

            message(
                app,
                ok
                    ? "Резервная копия создана"
                    : app.backups.errorMsg
            );

            if (ok) {

                app.player.record(
                    0, "backup"
                );

                app.savePlayer();

                state.closeSlots();
                app.settings.cancel();
            }

            return true;
        }

        if (
            state.slotAction ==
            SettingsV1::RestoreBackup
        ) {

            state.clearPending();

            bool ok =
                app.backups.prepareRestore(
                    id,
                    library,
                    app.player,
                    state.pending
                );

            if (!ok) {

                message(
                    app,
                    app.backups.errorMsg
                );

                return true;
            }

            state.restoreReady = true;

            state.closeSlots();
            app.settings.cancel();

            message(
                app,
                "Копия проверена"
            );

            return true;
        }

        return false;
    }

    inline bool updateConfirmation(
        AppV1::State& app,
        State& state,
        const Input::State& input,
        Lib::Store& library
    ) {

        if (input.pressed(Input::B_O)) {

            app.settings.cancel();
            state.clearPending();

            return true;
        }

        if (!input.pressed(Input::B_X))
            return false;

        if (
            app.settings.confirmation ==
            SettingsV1::ImportData
        ) {

            state.clearPending();

            bool ok =
                app.backups.prepareImport(
                    library,
                    app.player,
                    state.pending
                );

            if (ok) {

                state.restoreReady = true;

                message(
                    app,
                    "Импорт проверен"
                );

            } else {

                message(
                    app,
                    app.backups.errorMsg
                );
            }
        }

        app.settings.cancel();

        return true;
    }

    inline bool activate(
        AppV1::State& app,
        State& state,
        Lib::Store& library,
        Images::Cache& cache,
        int direction = 1
    ) {

        auto previous = library.settings;

        switch (app.settings.selected) {

            case SettingsV1::Theme: {

                int next =
                    (
                        app.design.theme +
                        direction +
                        Design::THEME_COUNT
                    ) % Design::THEME_COUNT;

                library.settings.theme = next;

                if (!saveSettings(
                    app, library
                )) {

                    library.settings = previous;

                    return true;
                }

                app.design.theme = next;

                app.design.changePage();

                return true;
            }

            case SettingsV1::Animations:

                library.settings.animations =
                    !library.settings.animations;

                if (!saveSettings(
                    app, library
                )) {

                    library.settings = previous;

                    app.applyAnimationSettings(
                        library
                    );

                    return true;
                }

                app.applyAnimationSettings(
                    library
                );

                if (
                    library.settings.performanceMode &&
                    library.settings.animations
                ) {

                    message(
                        app,
                        "Анимации включатся после отключения режима производительности"
                    );

                } else {

                    message(
                        app,
                        library.settings.animations
                            ? "Анимации включены"
                            : "Анимации выключены"
                    );
                }

                return true;

            case SettingsV1::Performance:

                library.settings.performanceMode =
                    !library.settings.performanceMode;

                if (!saveSettings(
                    app, library
                )) {

                    library.settings = previous;

                    return true;
                }

                cache.setPerformanceMode(
                    library.settings.performanceMode
                );

                app.applyAnimationSettings(
                    library
                );

                message(
                    app,
                    library.settings.performanceMode
                        ? "Режим производительности включён"
                        : "Режим производительности выключен"
                );

                return true;

            case SettingsV1::AutoBackup:

                library.settings.autoBackup =
                    !library.settings.autoBackup;

                if (!saveSettings(
                    app, library
                )) {

                    library.settings = previous;
                }

                return true;

            case SettingsV1::CreateBackup:

                openSlots(
                    app,
                    state,
                    SettingsV1::CreateBackup
                );

                return true;

            case SettingsV1::RestoreBackup:

                openSlots(
                    app,
                    state,
                    SettingsV1::RestoreBackup
                );

                return true;

            case SettingsV1::ExportData: {

                bool ok =
                    app.backups.exportData(
                        library,
                        app.player
                    );

                message(
                    app,
                    ok
                        ? "Экспорт: /data/gamelist/export.json"
                        : app.backups.errorMsg
                );

                return true;
            }

            case SettingsV1::ImportData:

                app.settings.confirm(
                    SettingsV1::ImportData
                );

                return true;

            case SettingsV1::About:

                message(
                    app,
                    "PS4 Library 1.1 | OpenOrbis"
                );

                return true;
        }

        return false;
    }

    inline bool update(
        AppV1::State& app,
        State& state,
        const Input::State& input,
        Lib::Store& library,
        Images::Cache& cache
    ) {

        if (state.restoreReady)
            return false;

        if (state.slotsOpen) {

            return updateSlots(
                app,
                state,
                input,
                library
            );
        }

        if (app.settings.confirmation >= 0) {

            return updateConfirmation(
                app,
                state,
                input,
                library
            );
        }

        int dy =
            InputNavigationV1::vertical(input);

        if (dy) {

            app.settings.move(dy);

            app.design.changeSelection();

            return true;
        }

        int dx =
            InputNavigationV1::horizontal(input);

        if (
            dx &&
            app.settings.selected ==
                SettingsV1::Theme
        ) {

            return activate(
                app,
                state,
                library,
                cache,
                dx
            );
        }

        if (input.pressed(Input::B_X)) {

            return activate(
                app,
                state,
                library,
                cache
            );
        }

        return false;
    }

    inline void drawSlots(
        Scene2D& scene,
        const AppV1::State& app,
        const State& state
    ) {

        if (!state.slotsOpen)
            return;

        const auto& theme =
            app.design.colors();

        Renderer::Rectangle panel = {
            410, 140, 1100, 800
        };

        rectangle(
            scene,
            Design::expand(panel, 4),
            theme.border
        );

        rectangle(
            scene,
            panel,
            theme.sidebar
        );

        titleFont.draw(
            scene,

            state.slotAction ==
                SettingsV1::CreateBackup

                ? "Создать копию"
                : "Восстановить копию",

            450, 210,
            theme.text,
            theme.sidebar,
            1020
        );

        for (int i = 0;
             i < BackupV1::SLOT_COUNT;
             i++) {

            std::string label =
                "Слот " +
                std::to_string(i + 1);

            std::string value =
                "Свободный";

            if (
                i < static_cast<int>(
                    state.slots.size()
                )
            ) {

                const auto& slot =
                    state.slots[i];

                if (slot.valid) {

                    value =
                        HistoryV1::formatDate(
                            slot.timestamp
                        ) +
                        " | Игр: " +
                        std::to_string(
                            slot.games
                        );

                } else if (slot.exists) {

                    value = "Повреждён";
                }
            }

            SettingsV1::drawRow(
                scene,
                {
                    450,
                    280 + i * 85,
                    1020,
                    70
                },
                label,
                value,
                state.selectedSlot == i,
                theme
            );
        }

        smallFont.drawCentered(
            scene,
            "X: выбрать | O: отмена",
            panel.x,
            870,
            panel.width,
            theme.secondary,
            theme.sidebar
        );
    }
}
