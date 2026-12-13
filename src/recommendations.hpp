#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <random>
#include <ctime>
#include <cstdint>

#include "catalog.hpp"
#include "library.hpp"

namespace Recommendations {

    struct GenreScore {
        std::string name;
        int score = 0;
        int count = 0;
    };

    struct Achievement {
        std::string name;
        std::string description;

        int progress = 0;
        int target = 1;

        bool unlocked() const {
            return progress >= target;
        }
    };

    struct Statistics {

        int total = 0;
        int planned = 0;
        int playing = 0;
        int completed = 0;
        int dropped = 0;
        int favorites = 0;
        int rated = 0;
        int notes = 0;

        float averageRating = 0.0f;

        std::vector<GenreScore> genres;
        std::vector<Achievement> achievements;

        int unlockedCount() const {

            int result = 0;

            for (const auto& a : achievements) {
                if (a.unlocked())
                    result++;
            }

            return result;
        }

        int completionPercent() const {

            int started =
                playing + completed + dropped;

            if (started <= 0)
                return 0;

            return completed * 100 / started;
        }
    };

    inline int preferenceWeight(
        const Lib::Entry& entry
    ) {

        int weight = 0;

        if (entry.status == 1)
            weight += 1;

        if (entry.status == 2)
            weight += 3;

        if (entry.status == 3)
            weight += 4;

        if (entry.status == 4)
            weight -= 2;

        if (entry.favorite)
            weight += 6;

        if (entry.rating > 0)
            weight += entry.rating - 5;

        return weight;
    }

    inline Statistics calculate(
        const Catalog::Database& database,
        const Lib::Store& store
    ) {

        Statistics stats;

        std::unordered_map<
            std::string,
            GenreScore
        > scores;

        int ratingSum = 0;

        for (const auto& kv : store.entries) {

            const Lib::Entry& entry = kv.second;

            if (!store.hasData(kv.first))
                continue;

            stats.total++;

            switch (entry.status) {

                case 1:
                    stats.planned++;
                    break;

                case 2:
                    stats.playing++;
                    break;

                case 3:
                    stats.completed++;
                    break;

                case 4:
                    stats.dropped++;
                    break;
            }

            if (entry.favorite)
                stats.favorites++;

            if (!entry.notes.empty())
                stats.notes++;

            if (entry.rating > 0) {

                stats.rated++;
                ratingSum += entry.rating;
            }

            const auto* game =
                database.findById(kv.first);

            if (!game)
                continue;

            int weight = preferenceWeight(entry);

            std::unordered_set<std::string> seen;

            for (const auto& genre : game->genres) {

                if (genre.empty())
                    continue;

                std::string key =
                    Catalog::normalize(genre);

                if (!seen.insert(key).second)
                    continue;

                auto& item = scores[key];

                item.name = genre;
                item.score += weight;
                item.count++;
            }
        }

        if (stats.rated > 0) {

            stats.averageRating =
                static_cast<float>(ratingSum) /
                stats.rated;
        }

        for (const auto& kv : scores) {

            if (kv.second.score > 0)
                stats.genres.push_back(kv.second);
        }

        std::sort(
            stats.genres.begin(),
            stats.genres.end(),

            [](const GenreScore& a,
               const GenreScore& b) {

                if (a.score != b.score)
                    return a.score > b.score;

                if (a.count != b.count)
                    return a.count > b.count;

                return a.name < b.name;
            }
        );

        stats.achievements = {

            {
                "Первый шаг",
                "Добавить первую игру",
                stats.total, 1
            },

            {
                "Коллекционер",
                "Добавить 10 игр",
                stats.total, 10
            },

            {
                "Большая коллекция",
                "Добавить 50 игр",
                stats.total, 50
            },

            {
                "Первый финал",
                "Пройти первую игру",
                stats.completed, 1
            },

            {
                "Опытный игрок",
                "Пройти 10 игр",
                stats.completed, 10
            },

            {
                "Ветеран",
                "Пройти 50 игр",
                stats.completed, 50
            },

            {
                "Критик",
                "Оценить 10 игр",
                stats.rated, 10
            },

            {
                "Любимые игры",
                "Добавить 10 игр в избранное",
                stats.favorites, 10
            },

            {
                "Личный дневник",
                "Написать 5 заметок",
                stats.notes, 5
            },

            {
                "Большие планы",
                "Добавить 20 игр в планы",
                stats.planned, 20
            }
        };

        return stats;
    }

    inline const Catalog::Game* randomGame(
        const Catalog::Database& database,
        const Lib::Store& store
    ) {

        std::vector<
            const Catalog::Game*
        > candidates;

        // Сначала игры из списка "В планах".
        for (const auto& game : database.all()) {

            if (store.get(game.id).status == 1)
                candidates.push_back(&game);
        }

        // Если планов нет, выбираем новую игру.
        if (candidates.empty()) {

            for (const auto& game : database.all()) {

                if (store.get(game.id).status == 0)
                    candidates.push_back(&game);
            }
        }

        // Не предлагаем пройденные или брошенные.
        if (candidates.empty())
            return nullptr;

        static std::mt19937 generator(
            static_cast<uint32_t>(
                std::time(nullptr)
            )
        );

        std::uniform_int_distribution<size_t>
            distribution(0, candidates.size() - 1);

        return candidates[
            distribution(generator)
        ];
    }

    struct Candidate {

        const Catalog::Game* game = nullptr;

        float score = 0.0f;
    };

    inline std::vector<const Catalog::Game*>
    recommend(
        const Catalog::Database& database,
        const Lib::Store& store,
        size_t limit = 8
    ) {

        Statistics stats =
            calculate(database, store);

        std::unordered_map<
            std::string, int
        > preferences;

        for (const auto& genre : stats.genres) {

            preferences[
                Catalog::normalize(genre.name)
            ] = genre.score;
        }

        std::vector<Candidate> candidates;

        candidates.reserve(database.count());

        for (const auto& game : database.all()) {

            Lib::Entry entry = store.get(game.id);

            // Рекомендуем ещё не добавленные игры.
            if (store.hasData(game.id))
                continue;

            float score =
                std::clamp(game.rating, 0.0f, 5.0f)
                * 2.0f;

            std::unordered_set<std::string> seen;

            for (const auto& genre : game.genres) {

                std::string key =
                    Catalog::normalize(genre);

                if (!seen.insert(key).second)
                    continue;

                auto it = preferences.find(key);

                if (it != preferences.end()) {

                    score += static_cast<float>(
                        std::min(it->second, 30)
                    ) * 0.35f;
                }
            }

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
                    return a.score > b.score;

                return a.game->id < b.game->id;
            }
        );

        std::vector<
            const Catalog::Game*
        > result;

        std::unordered_set<int> used;

        for (const auto& candidate : candidates) {

            if (result.size() >= limit)
                break;

            if (!used.insert(
                candidate.game->id
            ).second)
                continue;

            result.push_back(candidate.game);
        }

        return result;
    }

    inline std::vector<const Catalog::Game*>
    newest(
        const Catalog::Database& database,
        size_t limit = 8
    ) {

        std::vector<
            const Catalog::Game*
        > result;

        for (const auto& game : database.all())
            result.push_back(&game);

        std::sort(
            result.begin(),
            result.end(),

            [](const Catalog::Game* a,
               const Catalog::Game* b) {

                if (a->year != b->year)
                    return a->year > b->year;

                if (a->rating != b->rating)
                    return a->rating > b->rating;

                return a->id < b->id;
            }
        );

        if (result.size() > limit)
            result.resize(limit);

        return result;
    }
}
