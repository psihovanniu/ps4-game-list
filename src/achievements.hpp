
#pragma once

#include <string>
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <cerrno>

#include "library.hpp"
#include "recommendations.hpp"
#include "achievement_list.hpp"

namespace Achievements {

    class Store {

    private:

        std::unordered_set<std::string> unlocked;

        std::string path;

        bool writable = false;

        bool saveSet(
            const std::unordered_set<std::string>& values
        ) const {

            if (!writable || path.empty())
                return false;

            std::vector<std::string> sorted(
                values.begin(),
                values.end()
            );

            std::sort(
                sorted.begin(),
                sorted.end()
            );

            Lib::Json data;

            data["version"] = 1;
            data["unlocked"] = sorted;

            std::string previous;
            if (Lib::Store::readFile(path, previous)) {
                if (!Lib::Store::writeAtomic(path + ".bak", previous))
                    return false;
            } else if (access(path.c_str(), F_OK) == 0 || errno != ENOENT) {
                return false;
            }
            return Lib::Store::writeAtomic(
                path,
                data.dump(2)
            );
        }

        static bool isPlatinum(
            const Recommendations::Achievement& a
        ) {

            return AchievementList::rarity(a) ==
                   AchievementList::Platinum;
        }

    public:

        bool canSave() const { return writable; }

        bool load(const std::string& filename) {
            const auto backup = filename + ".bak";
            if (loadOne(filename)) {
                if (access(filename.c_str(), F_OK) == 0) return true;
                errno = 0;
                if (access(backup.c_str(), F_OK) != 0 && errno == ENOENT)
                    return true;
            }
            // Read the backup for display only. Preserve both files for recovery.
            unlocked.clear();
            if (access(backup.c_str(), F_OK) == 0)
                loadOne(backup);
            path = filename;
            writable = false;
            return false;
        }

    private:
        bool loadOne(const std::string& filename) {

            path = filename;
            writable = false;

            std::string data;

            if (!Lib::Store::readFile(path, data)) {

                errno = 0;

                if (access(path.c_str(), F_OK) != 0 &&
                    errno == ENOENT) {

                    unlocked.clear();
                    writable = true;

                    return true;
                }

                return false;
            }

            try {

                auto json = Lib::Json::parse(data);

                if (!json.is_object() ||
                    !json.contains("unlocked") ||
                    !json["unlocked"].is_array()) {

                    return false;
                }

                std::unordered_set<std::string> loaded;

                for (const auto& item :
                     json["unlocked"]) {

                    if (!item.is_string())
                        return false;

                    loaded.insert(
                        item.get<std::string>()
                    );
                }

                unlocked.swap(loaded);

                writable = true;

                return true;

            } catch (...) {

                return false;
            }
        }

    public:
        bool has(const std::string& name) const {

            return unlocked.find(name) !=
                   unlocked.end();
        }

        int count() const {

            return static_cast<int>(
                unlocked.size()
            );
        }

        bool save() const {

            return saveSet(unlocked);
        }

        void apply(
            Recommendations::Statistics& stats
        ) const {

            int completed = 0;

            for (auto& a : stats.achievements) {

                if (isPlatinum(a))
                    continue;

                if (has(a.name)) {

                    a.progress = a.target;
                    completed++;
                }
            }

            for (auto& a : stats.achievements) {

                if (!isPlatinum(a))
                    continue;

                a.progress = std::min(
                    completed,
                    a.target
                );

                if (has(a.name))
                    a.progress = a.target;
            }
        }

        bool synchronize(
            Recommendations::Statistics& stats,
            std::vector<
                Recommendations::Achievement
            >& earned
        ) {

            earned.clear();

            if (!writable) return false;

            if (stats.achievements.size() != 100)
                return false;

            std::unordered_set<std::string> names;

            int platinumCount = 0;

            for (const auto& a : stats.achievements) {

                if (!names.insert(a.name).second)
                    return false;

                if (isPlatinum(a))
                    platinumCount++;
            }

            if (platinumCount != 1)
                return false;

            auto next = unlocked;

            // Unlock regular achievements first.

            for (const auto& a : stats.achievements) {

                if (isPlatinum(a))
                    continue;

                if (!a.unlocked())
                    continue;

                if (next.insert(a.name).second) {

                    auto result = a;

                    result.progress = result.target;

                    earned.push_back(result);
                }
            }

            // Count only current regular achievements.

            int completed = 0;

            for (const auto& a : stats.achievements) {

                if (isPlatinum(a))
                    continue;

                if (next.count(a.name) != 0)
                    completed++;
            }

            // Unlock platinum last.

            for (const auto& a : stats.achievements) {

                if (!isPlatinum(a))
                    continue;

                if (completed != 99)
                    continue;

                if (next.insert(a.name).second) {

                    auto result = a;

                    result.progress = result.target;

                    earned.push_back(result);
                }
            }

            // Save before showing notifications.

            if (next != unlocked) {

                if (!saveSet(next)) {

                    earned.clear();

                    apply(stats);

                    return false;
                }

                unlocked.swap(next);
            }

            apply(stats);

            return true;
        }
    };
}
