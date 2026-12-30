#pragma once
#include "trophy_locale.hpp"
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>
#include <unordered_set>
#include <cerrno>

#include "app_v1.hpp"
#include "achievements.hpp"
#include "notifications.hpp"

namespace ProgressionV1 {

    inline int trophyXP(
        const Recommendations::Achievement& trophy
    ) {

        switch (AchievementList::rarity(trophy)) {

            case AchievementList::Bronze:
                return 50;

            case AchievementList::Silver:
                return 100;

            case AchievementList::Gold:
                return 250;

            case AchievementList::Platinum:
                return 1000;

            default:
                return 50;
        }
    }

    struct State {

        int xp = 0;

        bool initialized = false;

        std::unordered_set<std::string> rewarded;

        std::string path =
            "/data/gamelist/progression.json";

        int level() const {

            return 1 + xp / 500;
        }

        int progress() const {

            return xp % 500;
        }

        std::string encode() const {

            Lib::Json data;

            data["version"] = 1;
            data["xp"] = xp;

            std::vector<std::string> keys(
                rewarded.begin(),
                rewarded.end()
            );

            std::sort(
                keys.begin(),
                keys.end()
            );

            data["rewarded"] = keys;

            return data.dump(2);
        }

        bool decode(
            const std::string& text
        ) {

            try {

                auto data =
                    Lib::Json::parse(text);

                if (!data.is_object())
                    return false;

                if (data.value(
                    "version", 0
                ) != 1)
                    return false;

                if (!data.contains("xp") ||
                    !data["xp"].is_number_integer())
                    return false;

                long long loadedXP =
                    data.at("xp").get<long long>();

                if (loadedXP < 0 ||
                    loadedXP > 100000000)
                    return false;

                const auto& keys =
                    data.at("rewarded");

                if (!keys.is_array())
                    return false;

                std::unordered_set<
                    std::string
                > loaded;

                for (const auto& key : keys) {

                    if (!key.is_string())
                        return false;

                    loaded.insert(
                        key.get<std::string>()
                    );
                }

                rewarded.swap(loaded);

                xp = static_cast<int>(
                    loadedXP
                );

                initialized = true;

                return true;

            } catch (...) {

                return false;
            }
        }

        bool save() const {

            if (!initialized)
                return false;

            std::string previous;

            State validated;

            if (Lib::Store::readFile(
                path, previous
            ) && validated.decode(previous)) {

                if (!Lib::Store::writeAtomic(
                    path + ".bak",
                    previous
                )) {

                    return false;
                }
            }

            return Lib::Store::writeAtomic(
                path,
                encode()
            );
        }

        bool load() {

            initialized = false;

            std::string text;

            if (Lib::Store::readFile(
                path, text
            ) && decode(text)) {

                return true;
            }

            if (Lib::Store::readFile(
                path + ".bak", text
            ) && decode(text)) {

                if (!Lib::Store::writeAtomic(
                    path, text
                )) {

                    initialized = false;

                    return false;
                }

                return true;
            }

            errno = 0;

            bool missingMain =
                access(
                    path.c_str(), F_OK
                ) != 0 && errno == ENOENT;

            errno = 0;

            bool missingBackup =
                access(
                    (path + ".bak").c_str(),
                    F_OK
                ) != 0 && errno == ENOENT;

            if (missingMain &&
                missingBackup) {

                xp = 0;

                rewarded.clear();

                initialized = true;

                return true;
            }

            return false;
        }

        bool reward(
            const std::string& key,
            int amount
        ) {

            if (!initialized ||
                key.empty() ||
                amount <= 0)
                return false;

            if (!rewarded.insert(key).second)
                return false;

            xp = static_cast<int>(
                std::min(
                    100000000LL,
                    static_cast<long long>(xp)
                        + amount
                )
            );

            return true;
        }

        bool synchronize(
            const Lib::Store& library,
            const Achievements::Store& achievements,
            const Recommendations::Statistics& stats
        ) {

            if (!initialized)
                return false;

            int previousXP = xp;

            auto previousKeys = rewarded;

            for (const auto& item :
                 library.entries) {

                std::string id =
                    std::to_string(item.first);

                const auto& entry =
                    item.second;

                if (entry.status == 3) {

                    reward(
                        "completed:" + id,
                        100
                    );
                }

                if (entry.rating > 0) {

                    reward(
                        "rated:" + id,
                        10
                    );
                }

                if (!entry.notes.empty()) {

                    reward(
                        "notes:" + id,
                        15
                    );
                }
            }

            for (const auto& trophy :
                 stats.achievements) {

                if (!achievements.has(
                    trophy.name
                ))
                    continue;

                reward(
                    "trophy:" + trophy.name,
                    trophyXP(trophy)
                );
            }

            if (previousKeys == rewarded)
                return true;

            if (!save()) {

                xp = previousXP;

                rewarded.swap(previousKeys);

                return false;
            }

            return true;
        }
    };

    inline bool synchronizeDates(
        AppV1::State& app,
        const Achievements::Store& achievements,
        const Recommendations::Statistics& stats
    ) {

        std::vector<std::string> missing;

        for (const auto& trophy :
             stats.achievements) {

            if (!achievements.has(
                trophy.name
            ))
                continue;

            auto it =
                app.player.achievementDates.find(
                    trophy.name
                );

            if (it ==
                app.player.achievementDates.end()) {

                missing.push_back(
                    trophy.name
                );
            }
        }

        if (missing.empty())
            return true;

        auto previous =
            app.player.encode();

        for (const auto& name : missing) {

            app.player.achievement(name);
        }

        if (!app.savePlayer()) {

            app.player.decode(previous);

            return false;
        }

        return true;
    }

    inline bool update(
        AppV1::State& app,
        State& progression,
        const Lib::Store& library,
        Achievements::Store& achievements,
        Recommendations::Statistics& stats,
        Notifications::State& notifications,
        bool silent = false
    ) {

        int oldLevel =
            progression.level();

        std::vector<
            Recommendations::Achievement
        > earned;

        if (!achievements.synchronize(
            stats, earned
        )) {

            notifications.push(
                Notifications::Error,
                Locale::get(Locale::Key::Achievement_error),
                Locale::get(Locale::Key::Progress_not_saved)
            );

            return false;
        }

        bool datesSaved =
            synchronizeDates(
                app,
                achievements,
                stats
            );

        if (!datesSaved) {

            notifications.push(
                Notifications::Error,
                Locale::get(Locale::Key::Save_failed),
                Locale::get(Locale::Key::Trophy_dates_not_saved)
            );
        }

        bool xpSaved =
            progression.synchronize(
                library,
                achievements,
                stats
            );

        if (!xpSaved) {

            notifications.push(
                Notifications::Error,
                Locale::get(Locale::Key::XP_error),
                Locale::get(Locale::Key::XP_not_saved)
            );
        }

        if (!silent) {

            for (const auto& trophy :
                 earned) {

                notifications.push(
                    Notifications::Achievement,
                    Locale::get(Locale::Key::Achievement_unlocked),
                    Locale::trophy(trophy.name)
                );
            }

            if (xpSaved &&
                progression.level() > oldLevel) {

                notifications.push(
                    Notifications::Success,
                    Locale::get(Locale::Key::Level_up),
                    Locale::get(Locale::Key::Level) +
                        std::to_string(
                            progression.level()
                        )
                );
            }
        }

        app.trophies.rebuild(stats);

        return datesSaved && xpSaved;
    }
}
