#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <cerrno>
#include <cstdio>
#include <ctime>
#include <sys/stat.h>
#include <unistd.h>

#include "app_v1.hpp"
#include "achievements.hpp"
#include "input_settings_v1.hpp"

namespace RestoreV1 {

    inline void recoveryLog(
        const char* message
    ) {

        FILE* file = std::fopen(
            "/data/ps4lib_boot.log",
            "a"
        );

        if (!file)
            return;

        std::fprintf(
            file,
            "[%ld] RESTORE: %s\n",
            static_cast<long>(std::time(nullptr)),
            message
        );

        std::fclose(file);
    }

    inline void recoveryLogCode(
        const char* message,
        int code
    ) {

        char buffer[160];

        std::snprintf(
            buffer,
            sizeof(buffer),
            "%s (%d)",
            message,
            code
        );

        recoveryLog(buffer);
    }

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
                Locale::get(Locale::Key::Saves_unavailable);

            return false;
        }

        errno = 0;

        if (access(
            journalPath.c_str(), F_OK
        ) == 0 || errno != ENOENT) {

            app.settings.message =
                Locale::get(Locale::Key::Incomplete_import);

            return false;
        }

        std::vector<File> files;

        try {

            if (!pending.is_object() ||
                pending.value("format", "") !=
                    "PS4LibraryBackup" ||
                pending.value("version", 0) != 1) {

                app.settings.message =
                    Locale::get(Locale::Key::Unknown_backup_format);

                return false;
            }

            Lib::Store checkedLibrary;

            PlayerData::Store checkedPlayer;

            if (!checkedLibrary.decode(
                pending.at("library").dump()
            )) {

                app.settings.message =
                    Locale::get(Locale::Key::Library_damaged);

                return false;
            }

            if (!checkedPlayer.decode(
                pending.at("player").dump()
            )) {

                app.settings.message =
                    Locale::get(Locale::Key::Player_data_damaged);

                return false;
            }

            if (!validateAchievements(
                pending.at("achievements")
            )) {

                app.settings.message =
                    Locale::get(Locale::Key::Achievements_damaged);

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
                        Locale::get(Locale::Key::XP_data_damaged);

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
                Locale::get(Locale::Key::Backup_read_error);

            return false;
        }

        for (auto& file : files) {

            if (!allowedPath(file.path) ||
                !snapshot(file)) {

                app.settings.message =
                    Locale::get(Locale::Key::Originals_not_saved);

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
                Locale::get(Locale::Key::Recovery_log_too_large);

            return false;
        }

        if (!Lib::Store::writeAtomic(
            journalPath,
            journalData
        )) {

            app.settings.message =
                Locale::get(Locale::Key::Log_creation_failed);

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
                    Locale::get(Locale::Key::Recovery_required);
            }

            app.settings.message =
                recovered

                ? Locale::get(Locale::Key::Import_failed_Progress_restored)

                : Locale::get(Locale::Key::Recovery_failed_Log_saved);

            return false;
        }

        if (unlink(
            journalPath.c_str()
        ) != 0) {

            app.ready = false;
            app.playerReady = false;
            library.writable = false;

            app.error =
                Locale::get(Locale::Key::Recovery_incomplete);

            return false;
        }

        app.playerReady = true;
        Locale::set(library.settings.language);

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
            Locale::get(Locale::Key::Progress_restored_114);

        app.error.clear();

        return true;
    }

    inline bool recoverInterrupted() {

        const std::string path =
            "/data/gamelist/restore_pending.json";

        std::string text;

        recoveryLog("recovery started");

        if (!Lib::Store::readFile(
            path, text
        )) {

            const int readError = errno;

            struct stat info{};

            errno = 0;

            if (stat(path.c_str(), &info) != 0) {

                const int statError = errno;

                if (statError == ENOENT) {

                    recoveryLog(
                        "journal not found; recovery not needed"
                    );

                    return true;
                }

                recoveryLogCode(
                    "FAIL: cannot stat journal; errno",
                    statError
                );

                recoveryLogCode(
                    "readFile errno",
                    readError
                );

                return false;
            }

            recoveryLogCode(
                "readFile failed; errno",
                readError
            );

            if (S_ISREG(info.st_mode) &&
                info.st_size == 0) {

                std::string corruptPath =
                    path + ".corrupt";

                if (access(
                    corruptPath.c_str(), F_OK
                ) == 0) {

                    corruptPath += ".";

                    corruptPath += std::to_string(
                        static_cast<long long>(
                            std::time(nullptr)
                        )
                    );
                }

                errno = 0;

                if (std::rename(
                    path.c_str(),
                    corruptPath.c_str()
                ) == 0) {

                    recoveryLog(
                        "empty journal quarantined; recovery not needed"
                    );

                    return true;
                }

                recoveryLogCode(
                    "FAIL: cannot quarantine empty journal; errno",
                    errno
                );

                return false;
            }

            recoveryLogCode(
                "FAIL: journal exists but is unreadable; size",
                static_cast<int>(info.st_size)
            );

            return false;
        }

        recoveryLogCode(
            "journal read; bytes",
            static_cast<int>(text.size())
        );

        try {

            auto journal =
                Lib::Json::parse(text);

            recoveryLog("journal JSON parsed");

            if (journal.value("version", 0) != 1) {

                recoveryLog(
                    "FAIL: journal version is not 1"
                );

                return false;
            }

            const auto& items =
                journal.at("files");

            if (!items.is_array() ||
                items.size() < 3 ||
                items.size() > 7) {

                recoveryLog(
                    "FAIL: journal files array size/type"
                );

                return false;
            }

            recoveryLogCode(
                "journal file count",
                static_cast<int>(items.size())
            );

            std::vector<File> files;

            for (const auto& item : items) {

                File file;

                file.path =
                    item.at("path").get<
                        std::string
                    >();

                if (!allowedPath(file.path)) {

                    recoveryLog(
                        "FAIL: journal contains disallowed path"
                    );

                    return false;
                }

                if (!item.contains("existed") ||
                    !item["existed"].is_boolean() ||
                    !item.contains("previous") ||
                    !item["previous"].is_string()) {

                    recoveryLog(
                        "FAIL: invalid journal file fields"
                    );

                    return false;
                }

                file.existed =
                    item["existed"].get<bool>();

                file.previous =
                    item["previous"].get<std::string>();

                for (const auto& existing :
                     files) {

                    if (existing.path == file.path) {

                        recoveryLog(
                            "FAIL: duplicate journal path"
                        );

                        return false;
                    }
                }

                files.push_back(file);
            }

            recoveryLog("journal validated");

            if (!rollback(files)) {

                recoveryLog(
                    "FAIL: rollback returned false"
                );

                return false;
            }

            recoveryLog("rollback completed");

            if (!verifyOriginals(files)) {

                recoveryLog(
                    "FAIL: original files verification failed"
                );

                return false;
            }

            recoveryLog("original files verified");

            errno = 0;

            if (unlink(path.c_str()) != 0 &&
                errno != ENOENT) {

                recoveryLogCode(
                    "FAIL: cannot remove journal; errno",
                    errno
                );

                return false;
            }

            recoveryLog(
                "recovery completed successfully"
            );

            return true;

        } catch (...) {

            recoveryLog(
                "FAIL: exception while parsing/recovering journal"
            );

            return false;
        }
    }

}
