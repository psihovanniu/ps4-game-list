#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <random>
#include <cmath>
#include <ctime>

#include "catalog.hpp"
#include "library.hpp"
#include "player_data.hpp"

namespace RecommendationsV1 {

    struct Candidate {

        const Catalog::Game* game = nullptr;

        float score = 0.0f;
    };

    class Engine {

    private:

        std::unordered_map<
            std::string, float
        > genres;

        std::unordered_map<
            std::string, float
        > tags;

        std::vector<Candidate> candidates;

        std::mt19937 generator{

            static_cast<unsigned int>(
                std::time(nullptr)
            )
        };

        int lastRandomId = 0;

        static float weight(
            const Lib::Entry& entry,
            const PlayerData::GameInfo& info
        ) {

            float result = 0.0f;

            switch (entry.status) {

                case 1:
                    result += 1.0f;
                    break;

                case 2:
                    result += 3.0f;
                    break;

                case 3:
                    result += 4.0f;
                    break;

                case 4:
                    result -= 6.0f;
                    break;
            }

            if (entry.favorite)
                result += 7.0f;

            if (entry.rating > 0) {

                result +=
                    (entry.rating - 5.5f)
                    * 2.0f;
            }

            if (info.minutes > 0 &&
                entry.status != 4 &&
                entry.rating >= 6) {

                result += std::min<float>(
                    4.0f,
                    std::log1p(
                        info.minutes / 60.0f
                    )
                );
            }

            return result;
        }

        static void addPreferences(
            std::unordered_map<
                std::string, float
            >& preferences,

            const std::vector<
                std::string
            >& values,

            float value
        ) {

            std::unordered_set<
                std::string
            > seen;

            for (const auto& item : values) {

                auto key =
                    Catalog::normalize(item);

                if (key.empty() ||
                    !seen.insert(key).second)
                    continue;

                preferences[key] += value;
            }
        }

        static float match(
            const std::unordered_map<
                std::string, float
            >& preferences,

            const std::vector<
                std::string
            >& values
        ) {

            float result = 0.0f;

            int count = 0;

            std::unordered_set<
                std::string
            > seen;

            for (const auto& item : values) {

                auto key =
                    Catalog::normalize(item);

                if (!seen.insert(key).second)
                    continue;

                auto it =
                    preferences.find(key);

                if (it == preferences.end())
                    continue;

                result += std::clamp(
                    it->second,
                    -30.0f,
                    30.0f
                );

                count++;
            }

            return count > 0

                ? result / std::sqrt(
                    static_cast<float>(count)
                )

                : 0.0f;
        }

    public:

        void rebuild(
            const Catalog::Database& database,
            const Lib::Store& library,
            const PlayerData::Store& player
        ) {

            genres.clear();
            tags.clear();
            candidates.clear();

            candidates.reserve(
                database.count()
            );

            // Learn player preferences.

            for (const auto& game :
                 database.all()) {

                auto it =
                    library.entries.find(
                        game.id
                    );

                if (it ==
                    library.entries.end())
                    continue;

                const auto& entry =
                    it->second;

                auto info =
                    player.get(game.id);

                float value =
                    weight(entry, info);

                addPreferences(
                    genres,
                    game.genres,
                    value
                );

                addPreferences(
                    tags,
                    game.tags,
                    value * 0.35f
                );
            }

            // Rank available games.

            for (const auto& game :
                 database.all()) {

                auto entry =
                    library.get(game.id);

                if (entry.status == 3 ||
                    entry.status == 4 ||
                    entry.status == 2)
                    continue;

                if (entry.rating > 0 &&
                    entry.rating <= 4)
                    continue;

                float rating =
                    std::isfinite(game.rating)

                    ? std::clamp(
                        game.rating,
                        0.0f,
                        5.0f
                    )

                    : 0.0f;

                float score =
                    rating * 2.0f;

                score += match(
                    genres,
                    game.genres
                ) * 0.45f;

                score += match(
                    tags,
                    game.tags
                ) * 0.20f;

                if (entry.status == 1)
                    score += 4.0f;

                if (entry.favorite)
                    score += 2.0f;

                auto info =
                    player.get(game.id);

                score -= std::min(
                    3.0f,
                    info.views * 0.15f
                );

                candidates.push_back({
                    &game,
                    score
                });
            }

            std::sort(
                candidates.begin(),
                candidates.end(),

                [](const Candidate& a,
                   const Candidate& b) {

                    if (a.score != b.score)
                        return a.score >
                               b.score;

                    return a.game->id <
                           b.game->id;
                }
            );
        }

        std::vector<
            const Catalog::Game*
        > recommend(
            size_t limit = 8
        ) const {

            std::vector<
                const Catalog::Game*
            > result;

            std::unordered_set<int> used;

            for (const auto& item :
                 candidates) {

                if (result.size() >= limit)
                    break;

                if (!item.game)
                    continue;

                if (!used.insert(
                    item.game->id
                ).second)
                    continue;

                result.push_back(
                    item.game
                );
            }

            return result;
        }

        const Catalog::Game* featured(
            size_t poolSize = 12
        ) const {

            size_t count = std::min(
                poolSize,
                candidates.size()
            );

            if (count == 0)
                return nullptr;

            std::time_t now =
                std::time(nullptr);

            size_t day = now > 0

                ? static_cast<size_t>(
                    now / 86400
                )

                : 0;

            return candidates[
                day % count
            ].game;
        }

        const Catalog::Game* randomGame(
            bool horrorOnly = false
        ) {

            std::vector<
                const Catalog::Game*
            > pool;

            for (const auto& item :
                 candidates) {

                if (!item.game)
                    continue;

                if (horrorOnly &&
                    !item.game->isHorror)
                    continue;

                pool.push_back(item.game);

                if (pool.size() >= 40)
                    break;
            }

            if (pool.empty())
                return nullptr;

            if (pool.size() > 1) {

                pool.erase(

                    std::remove_if(
                        pool.begin(),
                        pool.end(),

                        [this](
                            const Catalog::Game* game
                        ) {

                            return game->id ==
                                   lastRandomId;
                        }
                    ),

                    pool.end()
                );
            }

            std::uniform_int_distribution<
                size_t
            > distribution(
                0,
                pool.size() - 1
            );

            const auto* result =
                pool[distribution(generator)];

            lastRandomId = result->id;

            return result;
        }

        size_t count() const {

            return candidates.size();
        }

        void clear() {

            genres.clear();
            tags.clear();
            candidates.clear();

            lastRandomId = 0;
        }
    };
}
