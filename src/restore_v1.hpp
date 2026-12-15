#pragma once

#include <string>
#include <vector>
#include <cerrno>
#include <unistd.h>

#include "app_v1.hpp"
#include "achievements.hpp"
#include "input_settings_v1.hpp"

namespace RestoreV1 {

    struct File {

        std::string path;
        std::string previous;
        std::string incoming;

        bool existed = false;
    };

    inline bool snapshot(File& file) {

        if (Lib::Store::readFile(
            file.path, file.previous
        )) {

            file.existed = true;
            return true;
        }

        errno = 0;

        if (access(
            file.path.c_str(), F_OK
        ) != 0 && errno == ENOENT) {

            file.existed = false;
            return true;
        }

        return false;
    }

    inline bool rollback(
        const std::vector<File>& files
    ) {

        bool ok = true;

        for (const auto& file : files) {

            if (file.existed) {

                if (!Lib::Store::writeAtomic(
                    file.path,
                    file.previous
                )) {

                    ok = false;
                }

            } else {

                errno = 0;

                if (unlink(
                    file.path.c_str()
                ) != 0 && errno != ENOENT) {

                    ok = false;
                }
            }
        }

        return ok;
    }

    inline bool validateAchievements(
        const Lib::Json& data
    ) {

        if (!data.is_object() ||
            !data.contains("unlocked") ||
            !data["unlocked"].is_array())
            return false;

        for (const auto& item :
             data["unlocked"]) {

            if (!item.is_string())
                return false;
        }

        return true;
    }

    inline bool validateProgression(
        const Lib::Json& data
    ) {

        try {

            if (!data.is_object())
                return false;

            if (!data.contains("version") ||
                !data["version"].is_number_integer() ||
                data["version"] != 1)
                return false;

            if (!data.contains("xp") ||
                !data["xp"].is_number_integer())
                return false;

            if (data["xp"] < 0 ||
                data["xp"] > 100000000)
                return false;

            if (!data.contains("rewarded") ||
                !data["rewarded"].is_array())
                return false;

            for (const auto& item :
                 data["rewarded"]) {

                if (!item.is_string())
                    return false;
            }

            return true;

        } catch (...) {

            return false;
        }
    }

    inline void addFile(
        std::vector<File>& files,
        const std::string& path,
        const std::string& incoming,
        bool withBackup
    ) {

        files.push_back({

            path,
            "",
            incoming,
            false
        });

        if (withBackup) {

            files.push_back({

                path + ".bak",
                "",
                incoming,
                false
            });
        }
    }

    inline bool allowedPath(
        const std::string& path
    ) {

        return

            path ==
                "/data/gamelist/library.json" ||

            path ==
                "/data/gamelist/library.json.bak" ||

            path ==
                "/data/gamelist/player_data.json" ||

            path ==
                "/data/gamelist/player_data.json.bak" ||

            path ==
                "/data/gamelist/achievements.json" ||

            path ==
                "/data/gamelist/progression.json" ||

            path ==
                "/data/gamelist/progression.json.bak";
    }

    inline bool verifyOriginals(
        const std::vector<File>& files
    ) {

        for (const auto& file : files) {

            if (file.existed) {

                std::string check;

                if (!Lib::Store::readFile(
                    file.path, check
                ) || check != file.previous) {

                    return false;
                }

            } else {

                errno = 0;

                if (access(
                    file.path.c_str(), F_OK
                ) == 0 || errno != ENOENT) {

                    return false;
                }
            }
        }

        return true;
    }

    inline bool apply(
        AppV1::State& app,
        InputSettingsV1::State& state,
        Lib::Store& library,
        Achievements::Store& achievements,
        Images::Cache& cache
    ) {

        if (!state.restoreReady)
            return false;

        auto pending = state.pending;

        state.clearPending();

        const std::string libraryPath =
            library.path;

        const std::string playerPath =
            "/data/gamelist/player_data.json";

        const std::string achievementsPath =
            "/data/gamelist/achievements.json";

        const std::string progressionPath =
            "/data/gamelist/progression.json";

        const std::string journalPath =
            "/data/gamelist/restore_pending.json";

        if (libraryPath.empty() ||
            !library.writable ||
            !app.playerReady) {

            app.settings.message =
                "Сохранения недоступны";

            return false;
        }

        errno = 0;

        if (access(
            journalPath.c_str(), F_OK
        ) == 0 || errno != ENOENT) {

            app.settings.message =
                "Обнаружен незавершённый импорт";

            return false;
        }

        std::vector<File> files;

        try {

            if (!pending.is_object() ||
                pending.value("format", "") !=
                    "PS4LibraryBackup" ||
                pending.value("version", 0) != 1) {

                app.settings.message =
                    "Неизвестный формат копии";

                return false;
            }

            Lib::Store checkedLibrary;

            PlayerData::Store checkedPlayer;

            if (!checkedLibrary.decode(
                pending.at("library").dump()
            )) {

                app.settings.message =
                    "Повреждена библиотека";

                return false;
            }

            if (!checkedPlayer.decode(
                pending.at("player").dump()
            )) {

                app.settings.message =
                    "Повреждены данные игрока";

                return false;
            }

            if (!validateAchievements(
                pending.at("achievements")
            )) {

                app.settings.message =
                    "Повреждены достижения";

                return false;
            }

            Lib::Json progression;

            if (pending.contains("progression")) {

                progression =
                    pending.at("progression");

                if (!validateProgression(
                    progression
                )) {

                    app.settings.message =
                        "Повреждены данные XP";

                    return false;
                }

            } else {

                progression = {

                    {"version", 1},
                    {"xp", 0},
                    {"rewarded", Lib::Json::array()}
                };
            }

            addFile(
                files,
                libraryPath,
                pending.at("library").dump(2),
                true
            );

            addFile(
                files,
                playerPath,
                pending.at("player").dump(2),
                true
            );

            addFile(
                files,
                achievementsPath,
                pending.at("achievements").dump(2),
                false
            );

            addFile(
                files,
                progressionPath,
                progression.dump(2),
                true
            );

        } catch (...) {

            app.settings.message =
                "Ошибка чтения резервной копии";

            return false;
        }

        for (auto& file : files) {

            if (!allowedPath(file.path) ||
                !snapshot(file)) {

                app.settings.message =
                    "Не удалось сохранить оригиналы";

                return false;
            }
        }

        Lib::Json journal;

        journal["version"] = 1;

        journal["files"] =
            Lib::Json::array();

        for (const auto& file : files) {

            journal["files"].push_back({

                {"path", file.path},
                {"existed", file.existed},
                {"previous", file.previous}
            });
        }

        std::string journalData =
            journal.dump();

        if (journalData.size() >
            16 * 1024 * 1024) {

            app.settings.message =
                "Журнал восстановления слишком большой";

            return false;
        }

        if (!Lib::Store::writeAtomic(
            journalPath,
            journalData
        )) {

            app.settings.message =
                "Ошибка создания журнала";

            return false;
        }

        bool written = true;

        for (const auto& file : files) {

            if (!Lib::Store::writeAtomic(
                file.path,
                file.incoming
            )) {

                written = false;
                break;
            }

            std::string check;

            if (!Lib::Store::readFile(
                file.path, check
            ) || check != file.incoming) {

                written = false;
                break;
            }
        }

        bool loaded = false;

        if (written) {

            bool a = library.load(
                libraryPath
            );

            bool b = app.player.load(
                playerPath
            );

            bool c = achievements.load(
                achievementsPath
            );

            loaded = a && b && c;
        }

        if (!written || !loaded) {

            bool recovered =
                rollback(files);

            recovered =
                recovered &&
                verifyOriginals(files);

            bool a = library.load(
                libraryPath
            );

            bool b = app.player.load(
                playerPath
            );

            bool c = achievements.load(
                achievementsPath
            );

            recovered =
                recovered && a && b && c;

            if (recovered) {

                errno = 0;

                if (unlink(
                    journalPath.c_str()
                ) != 0 && errno != ENOENT) {

                    recovered = false;
                }
            }

            if (!recovered) {

                app.ready = false;
                app.playerReady = false;
                library.writable = false;

                app.error =
                    "Требуется восстановление данных";
            }

            app.settings.message =
                recovered

                ? "Ошибка импорта. Прогресс восстановлен"

                : "Ошибка восстановления. Сохранён журнал";

            return false;
        }

        if (unlink(
            journalPath.c_str()
        ) != 0) {

            app.ready = false;
            app.playerReady = false;
            library.writable = false;

            app.error =
                "Не удалось завершить восстановление";

            return false;
        }

        app.playerReady = true;

        app.design.theme = std::clamp(
            library.settings.theme,
            0,
            Design::THEME_COUNT - 1
        );

        cache.clear();

        cache.setPerformanceMode(
            library.settings.performanceMode
        );

        app.applyAnimationSettings(
            library
        );

        app.settings.message =
            "Прогресс успешно восстановлен";

        app.error.clear();

        return true;
    }

    inline bool recoverInterrupted() {

        const std::string path =
            "/data/gamelist/restore_pending.json";

        std::string text;

        if (!Lib::Store::readFile(
            path, text
        )) {

            errno = 0;

            return access(
                path.c_str(), F_OK
            ) != 0 && errno == ENOENT;
        }

        try {

            auto journal =
                Lib::Json::parse(text);

            if (journal.value("version", 0) != 1)
                return false;

            const auto& items =
                journal.at("files");

            if (!items.is_array() ||
                items.size() < 3 ||
                items.size() > 7)
                return false;

            std::vector<File> files;

            for (const auto& item : items) {

                File file;

                file.path =
                    item.at("path").get<
                        std::string
                    >();

                if (!allowedPath(file.path))
                    return false;

                if (!item.contains("existed") ||
                    !item["existed"].is_boolean() ||
                    !item.contains("previous") ||
                    !item["previous"].is_string()) {

                    return false;
                }

                file.existed =
                    item["existed"].get<bool>();

                file.previous =
                    item["previous"].get<std::string>();

                for (const auto& existing :
                     files) {

                    if (existing.path == file.path)
                        return false;
                }

                files.push_back(file);
            }

            if (!rollback(files))
                return false;

            if (!verifyOriginals(files))
                return false;

            if (unlink(path.c_str()) != 0 &&
                errno != ENOENT) {

                return false;
            }

            return true;

        } catch (...) {

            return false;
        }
    }

}
