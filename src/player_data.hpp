#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <ctime>
#include <cstdint>
#include <cerrno>

#include "library.hpp"

namespace PlayerData {

    struct GameInfo {

        int minutes = 0;

        int views = 0;

        long long lastViewed = 0;
        long long completedAt = 0;
    };

    struct Collection {

        int id = 0;

        std::string name;

        std::vector<int> games;
    };

    struct Activity {

        int gameId = 0;

        std::string action;

        long long timestamp = 0;
    };

    class Store {

    private:

        std::string path;

        bool writable = false;

        int nextCollectionId = 1;

        static constexpr size_t MAX_ACTIVITY = 1000;

    public:

        std::unordered_map<int, GameInfo> games;

        std::vector<Collection> collections;

        std::vector<Activity> activity;

        std::unordered_map<
            std::string, long long
        > achievementDates;

        std::string errorMsg;

        static long long now() {

            return static_cast<long long>(
                std::time(nullptr)
            );
        }

        GameInfo get(int id) const {

            auto it = games.find(id);

            if (it == games.end())
                return GameInfo{};

            return it->second;
        }

        void record(
            int gameId,
            const std::string& action
        ) {

            activity.push_back({
                gameId,
                action,
                now()
            });

            if (activity.size() > MAX_ACTIVITY) {

                activity.erase(
                    activity.begin(),
                    activity.begin() +
                    (activity.size() - MAX_ACTIVITY)
                );
            }
        }

        void viewed(int id) {

            if (id <= 0)
                return;

            auto& game = games[id];

            game.views = std::min(
                game.views + 1,
                1000000
            );

            game.lastViewed = now();
        }

        void setMinutes(int id, int minutes) {

            if (id <= 0)
                return;

            games[id].minutes = std::clamp(
                minutes, 0, 6000000
            );

            record(id, "playtime");
        }

        void completed(int id) {

            if (id <= 0)
                return;

            if (games[id].completedAt == 0)
                games[id].completedAt = now();

            record(id, "completed");
        }

        void achievement(
            const std::string& name
        ) {

            if (achievementDates.emplace(
                name, now()
            ).second) {

                record(
                    0,
                    "achievement:" + name
                );
            }
        }

        int createCollection(
            const std::string& name
        ) {

            if (name.empty() ||
                name.size() > 256 ||
                collections.size() >= 100 ||
                nextCollectionId >= 1000000)
                return -1;

            int id = nextCollectionId++;

            collections.push_back({
                id, name, {}
            });

            record(0, "collection_created");

            return id;
        }

        Collection* findCollection(int id) {

            for (auto& collection : collections) {

                if (collection.id == id)
                    return &collection;
            }

            return nullptr;
        }

        bool renameCollection(
            int id,
            const std::string& name
        ) {

            auto* collection = findCollection(id);

            if (!collection ||
                name.empty() ||
                name.size() > 256)
                return false;

            collection->name = name;

            return true;
        }

        bool deleteCollection(int id) {

            auto oldSize = collections.size();

            collections.erase(

                std::remove_if(
                    collections.begin(),
                    collections.end(),

                    [id](const Collection& c) {
                        return c.id == id;
                    }
                ),

                collections.end()
            );

            return oldSize != collections.size();
        }

        bool toggleCollectionGame(
            int collectionId,
            int gameId
        ) {

            auto* collection =
                findCollection(collectionId);

            if (!collection || gameId <= 0)
                return false;

            auto& items = collection->games;

            auto it = std::find(
                items.begin(),
                items.end(),
                gameId
            );

            if (it != items.end()) {

                items.erase(it);

            } else {

                if (items.size() >= 20000)
                    return false;

                items.push_back(gameId);
            }

            return true;
        }

        std::vector<int> recentGames(
            size_t limit = 20
        ) const {

            std::vector<int> result;

            for (const auto& item : games) {

                if (item.second.lastViewed > 0)
                    result.push_back(item.first);
            }

            std::sort(
                result.begin(),
                result.end(),

                [this](int a, int b) {

                    auto first =
                        games.at(a).lastViewed;

                    auto second =
                        games.at(b).lastViewed;

                    if (first != second)
                        return first > second;

                    return a < b;
                }
            );

            if (result.size() > limit)
                result.resize(limit);

            return result;
        }

        long long totalMinutes() const {

            long long total = 0;

            for (const auto& item : games)
                total += item.second.minutes;

            return total;
        }

        int level(int xp) const {

            return 1 + std::max(0, xp) / 500;
        }

        int levelProgress(int xp) const {

            return std::max(0, xp) % 500;
        }

        int calculateXP(
            const Lib::Store& library,
            int unlockedAchievements
        ) const {

            int xp = 0;

            for (const auto& item :
                 library.entries) {

                const auto& entry = item.second;

                if (entry.status == 3)
                    xp += 100;

                if (entry.rating > 0)
                    xp += 10;

                if (!entry.notes.empty())
                    xp += 15;
            }

            xp += std::clamp(
                unlockedAchievements, 0, 100
            ) * 50;

            return xp;
        }

        std::string encode() const {

            Lib::Json j;

            j["version"] = 1;

            j["nextCollectionId"] =
                nextCollectionId;

            j["games"] = Lib::Json::array();

            for (const auto& item : games) {

                const auto& g = item.second;

                j["games"].push_back({
                    {"id", item.first},
                    {"minutes", g.minutes},
                    {"views", g.views},
                    {"lastViewed", g.lastViewed},
                    {"completedAt", g.completedAt}
                });
            }

            j["collections"] = Lib::Json::array();

            for (const auto& c : collections) {

                j["collections"].push_back({
                    {"id", c.id},
                    {"name", c.name},
                    {"games", c.games}
                });
            }

            j["activity"] = Lib::Json::array();

            for (const auto& a : activity) {

                j["activity"].push_back({
                    {"gameId", a.gameId},
                    {"action", a.action},
                    {"timestamp", a.timestamp}
                });
            }

            j["achievementDates"] =
                achievementDates;

            return j.dump(2);
        }

        bool decode(const std::string& data) {

            try {

                auto j = Lib::Json::parse(data);

                if (!j.is_object() ||
                    j.value("version", 0) != 1)
                    return false;

                Store loaded;

                loaded.nextCollectionId =
                    std::clamp(
                        j.value("nextCollectionId", 1),
                        1, 1000000
                    );

                for (const auto& item :
                     j.at("games")) {

                    int id = item.value("id", 0);

                    if (id <= 0)
                        continue;

                    GameInfo g;

                    g.minutes = std::clamp(
                        item.value("minutes", 0),
                        0, 6000000
                    );

                    g.views = std::clamp(
                        item.value("views", 0),
                        0, 1000000
                    );

                    g.lastViewed = std::max(
                        0LL,
                        item.value("lastViewed", 0LL)
                    );

                    g.completedAt = std::max(
                        0LL,
                        item.value("completedAt", 0LL)
                    );

                    loaded.games[id] = g;
                }

                for (const auto& item :
                     j.at("collections")) {

                    Collection c;

                    c.id = item.value("id", 0);

                    c.name = item.value(
                        "name", std::string()
                    );

                    if (c.id <= 0 ||
                        c.id >= 1000000 ||
                        c.name.empty() ||
                        c.name.size() > 256 ||
                        loaded.findCollection(c.id))
                        return false;

                    c.games = item.at("games")
                        .get<std::vector<int>>();

                    c.games.erase(

                        std::remove_if(
                            c.games.begin(),
                            c.games.end(),
                            [](int id) {
                                return id <= 0;
                            }
                        ),

                        c.games.end()
                    );

                    std::sort(
                        c.games.begin(),
                        c.games.end()
                    );

                    c.games.erase(
                        std::unique(
                            c.games.begin(),
                            c.games.end()
                        ),
                        c.games.end()
                    );

                    if (c.games.size() > 20000 ||
                        loaded.collections.size() >= 100)
                        return false;

                    loaded.collections.push_back(c);

                    loaded.nextCollectionId =
                        std::max(
                            loaded.nextCollectionId,
                            c.id + 1
                        );
                }

                for (const auto& item :
                     j.at("activity")) {

                    Activity a;

                    a.gameId =
                        item.value("gameId", 0);

                    a.action = item.value(
                        "action", std::string()
                    );

                    a.timestamp =
                        item.value("timestamp", 0LL);

                    loaded.activity.push_back(a);
                }

                if (loaded.activity.size() >
                    MAX_ACTIVITY) {

                    loaded.activity.erase(
                        loaded.activity.begin(),
                        loaded.activity.end() -
                        MAX_ACTIVITY
                    );
                }

                if (j.contains("achievementDates")) {

                    loaded.achievementDates =
                        j["achievementDates"].get<
                            std::unordered_map<
                                std::string,
                                long long
                            >
                        >();
                }

                games.swap(loaded.games);

                collections.swap(
                    loaded.collections
                );

                activity.swap(loaded.activity);

                achievementDates.swap(
                    loaded.achievementDates
                );

                nextCollectionId =
                    loaded.nextCollectionId;

                return true;

            } catch (...) {

                return false;
            }
        }

        bool load(const std::string& filename) {

            path = filename;

            writable = false;

            errorMsg.clear();

            std::string data;

            // Capture fopen errors directly. A failed access() probe alone
            // must never turn an unreadable save into an empty profile.
            auto inspect = [&](const std::string& file) -> std::string {
                errno = 0;
                FILE* f = std::fopen(file.c_str(), "rb");
                if (!f) {
                    const int code = errno;
                    if (code == ENOENT) return "missing";
                    return "open errno=" + std::to_string(code);
                }
                std::fclose(f);
                if (!Lib::Store::readFile(file, data)) return "read failed";
                if (data.empty()) return "empty";
                return decode(data) ? "ok" : "invalid JSON or schema";
            };
            const auto mainState = inspect(path);
            if (mainState == "ok") {
                writable = true;
                return true;
            }
            const auto backupState = inspect(path + ".bak");
            errorMsg = "player_data.json: " + mainState + ", backup: " + backupState;
            if (backupState == "ok") {
                writable = true;
                return true;
            }
            const bool missingMain = mainState == "missing";
            const bool missingBackup = backupState == "missing";

            if (missingMain && missingBackup) {

                games.clear();
                collections.clear();
                activity.clear();
                achievementDates.clear();

                nextCollectionId = 1;

                writable = true;

                return true;
            }



            return false;
        }

        bool save() {

            errorMsg.clear();

            if (!writable || path.empty()) {

                errorMsg = "Player data is read-only";

                return false;
            }

            std::string previous;

            Store validated;

            if (Lib::Store::readFile(
                path, previous
            ) && validated.decode(previous)) {

                if (!Lib::Store::writeAtomic(
                    path + ".bak",
                    previous
                )) {

                    errorMsg = "Backup failed";

                    return false;
                }
            }

            if (!Lib::Store::writeAtomic(
                path, encode()
            )) {

                errorMsg = "Player data save failed";

                return false;
            }

            return true;
        }
    };
}
