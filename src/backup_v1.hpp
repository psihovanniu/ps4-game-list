#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>
#include <ctime>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>

#include "library.hpp"
#include "player_data.hpp"

namespace BackupV1 {

    using Json = Lib::Json;

    constexpr int SLOT_COUNT = 5;

    inline const std::string ROOT =
        "/data/gamelist/";

    inline const std::string DIRECTORY =
        ROOT + "backups/";

    inline const std::string EXPORT_PATH =
        ROOT + "export.json";

    inline const std::string IMPORT_PATH =
        ROOT + "import.json";

    inline const std::string RECOVERY_PATH =
        ROOT + "before_restore.json";

    struct Slot {

        int id = 0;

        bool exists = false;
        bool valid = false;

        long long timestamp = 0;

        int games = 0;
        int collections = 0;
        int achievements = 0;
        int xp = 0;
    };

    class Store {

    private:

        static bool ensureDirectory() {

            if (mkdir(
                DIRECTORY.c_str(), 0777
            ) == 0)
                return true;

            if (errno != EEXIST)
                return false;

            struct stat info{};

            return stat(
                DIRECTORY.c_str(), &info
            ) == 0 &&
                S_ISDIR(info.st_mode);
        }

        static std::string slotPath(int id) {

            return DIRECTORY +
                "slot_" +
                std::to_string(id + 1) +
                ".json";
        }

        static bool validSlot(int id) {

            return id >= 0 &&
                id < SLOT_COUNT;
        }

        static bool missing(
            const std::string& path
        ) {

            errno = 0;

            return access(
                path.c_str(), F_OK
            ) != 0 && errno == ENOENT;
        }

        static bool validAchievements(
            const Json& data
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

        static bool validProgression(
            const Json& data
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

        static bool readProgression(
            const std::string& path,
            Json& result
        ) {

            std::string text;

            if (!Lib::Store::readFile(
                path, text
            ))
                return false;

            try {

                Json parsed =
                    Json::parse(text);

                if (!validProgression(parsed))
                    return false;

                result = parsed;

                return true;

            } catch (...) {

                return false;
            }
        }

        static bool collectProgression(
            Json& result
        ) {

            const std::string path =
                ROOT + "progression.json";

            const std::string backup =
                path + ".bak";

            if (readProgression(
                path, result
            ))
                return true;

            if (readProgression(
                backup, result
            ))
                return true;

            if (!missing(path) ||
                !missing(backup))
                return false;

            result = {

                {"version", 1},
                {"xp", 0},
                {"rewarded", Json::array()}
            };

            return true;
        }

        static bool validate(
            const Json& data
        ) {

            try {

                if (!data.is_object() ||
                    data.value("format", "") !=
                        "PS4LibraryBackup" ||
                    data.value("version", 0) != 1)
                    return false;

                Lib::Store library;

                PlayerData::Store player;

                if (!library.decode(
                    data.at("library").dump()
                ))
                    return false;

                if (!player.decode(
                    data.at("player").dump()
                ))
                    return false;

                if (!validAchievements(
                    data.at("achievements")
                ))
                    return false;

                if (data.contains("progression")) {

                    if (!validProgression(
                        data.at("progression")
                    ))
                        return false;
                }

                return true;

            } catch (...) {

                return false;
            }
        }

        static bool readBundle(
            const std::string& path,
            Json& result
        ) {

            std::string text;

            if (!Lib::Store::readFile(
                path, text
            ))
                return false;

            try {

                result = Json::parse(text);

                return validate(result);

            } catch (...) {

                return false;
            }
        }

        static bool collect(
            const Lib::Store& library,
            const PlayerData::Store& player,
            Json& result
        ) {

            try {

                Json achievements = {

                    {"version", 1},

                    {
                        "unlocked",
                        Json::array()
                    }
                };

                std::string text;

                std::string path =
                    ROOT + "achievements.json";

                if (Lib::Store::readFile(
                    path, text
                )) {

                    achievements =
                        Json::parse(text);

                    if (!validAchievements(
                        achievements
                    ))
                        return false;

                } else {

                    if (!missing(path))
                        return false;
                }

                Json progression;

                if (!collectProgression(
                    progression
                ))
                    return false;

                result = {

                    {"format", "PS4LibraryBackup"},
                    {"version", 1},

                    {
                        "timestamp",
                        PlayerData::Store::now()
                    },

                    {
                        "library",
                        Json::parse(library.encode())
                    },

                    {
                        "player",
                        Json::parse(player.encode())
                    },

                    {
                        "achievements",
                        achievements
                    },

                    {
                        "progression",
                        progression
                    }
                };

                return validate(result);

            } catch (...) {

                return false;
            }
        }

        bool writeBundle(
            const std::string& path,
            const Json& data
        ) {

            if (!validate(data)) {

                errorMsg =
                    Locale::get(Locale::Key::Invalid_data);

                return false;
            }

            std::string encoded =
                data.dump(2);

            if (encoded.size() >
                16 * 1024 * 1024) {

                errorMsg =
                    Locale::get(Locale::Key::Backup_too_large);

                return false;
            }

            if (!Lib::Store::writeAtomic(
                path, encoded
            )) {

                errorMsg =
                    Locale::get(Locale::Key::Write_failed);

                return false;
            }

            return true;
        }

    public:

        std::string errorMsg;

        bool create(
            int id,
            const Lib::Store& library,
            const PlayerData::Store& player
        ) {

            errorMsg.clear();

            if (!validSlot(id) ||
                !ensureDirectory()) {

                errorMsg =
                    Locale::get(Locale::Key::Slot_unavailable);

                return false;
            }

            Json data;

            if (!collect(
                library, player, data
            )) {

                errorMsg =
                    Locale::get(Locale::Key::Read_failed);

                return false;
            }

            return writeBundle(
                slotPath(id), data
            );
        }

        std::vector<Slot> list() const {

            std::vector<Slot> result;

            for (int i = 0;
                 i < SLOT_COUNT;
                 i++) {

                Slot slot;

                slot.id = i;

                auto path = slotPath(i);

                slot.exists =
                    access(
                        path.c_str(), F_OK
                    ) == 0;

                Json data;

                if (slot.exists &&
                    readBundle(path, data)) {

                    slot.valid = true;

                    slot.timestamp =
                        data.value(
                            "timestamp", 0LL
                        );

                    slot.games =
                        static_cast<int>(
                            data["library"]
                                ["entries"].size()
                        );

                    slot.collections =
                        static_cast<int>(
                            data["player"]
                                ["collections"].size()
                        );

                    slot.achievements =
                        static_cast<int>(
                            data["achievements"]
                                ["unlocked"].size()
                        );

                    if (data.contains("progression")) {

                        slot.xp =
                            data["progression"]
                                .value("xp", 0);
                    }
                }

                result.push_back(slot);
            }

            return result;
        }

        bool exportData(
            const Lib::Store& library,
            const PlayerData::Store& player
        ) {

            errorMsg.clear();

            Json data;

            if (!collect(
                library, player, data
            )) {

                errorMsg =
                    Locale::get(Locale::Key::Export_failed);

                return false;
            }

            return writeBundle(
                EXPORT_PATH, data
            );
        }

        bool prepareRestore(
            int id,
            const Lib::Store& library,
            const PlayerData::Store& player,
            Json& pending
        ) {

            errorMsg.clear();

            pending = Json();

            if (!validSlot(id)) {

                errorMsg =
                    Locale::get(Locale::Key::Invalid_slot);

                return false;
            }

            return prepareFromFile(
                slotPath(id),
                library,
                player,
                pending
            );
        }

        bool prepareImport(
            const Lib::Store& library,
            const PlayerData::Store& player,
            Json& pending
        ) {

            return prepareFromFile(
                IMPORT_PATH,
                library,
                player,
                pending
            );
        }

        bool prepareFromFile(
            const std::string& path,
            const Lib::Store& library,
            const PlayerData::Store& player,
            Json& pending
        ) {

            errorMsg.clear();

            pending = Json();

            Json incoming;

            if (!readBundle(
                path, incoming
            )) {

                errorMsg =
                    Locale::get(Locale::Key::Missing_or_damaged_backup);

                return false;
            }

            Json current;

            if (!collect(
                library, player, current
            )) {

                errorMsg =
                    Locale::get(Locale::Key::Could_not_save_progress_15);

                return false;
            }

            if (!writeBundle(
                RECOVERY_PATH, current
            ))
                return false;

            pending = incoming;

            return true;
        }
    };
}
