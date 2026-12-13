
#pragma once

#include <unordered_map>
#include <vector>
#include <string>
#include <algorithm>

#include "catalog.hpp"

namespace CatalogIndex {

    class Index {

    private:

        std::unordered_map<
            int, size_t
        > byId;

        std::unordered_map<
            std::string,
            std::vector<int>
        > byGenre;

        std::vector<int> horrorGames;

        const Catalog::Database* database =
            nullptr;

    public:

        void clear() {

            database = nullptr;

            byId.clear();
            byGenre.clear();
            horrorGames.clear();
        }

        bool rebuild(
            const Catalog::Database& source
        ) {

            clear();

            const auto& games = source.all();

            byId.reserve(games.size());

            for (size_t i = 0;
                 i < games.size();
                 i++) {

                const auto& game = games[i];

                if (game.id <= 0 ||
                    !byId.emplace(
                        game.id, i
                    ).second) {

                    clear();

                    return false;
                }

                for (const auto& genre :
                     game.genres) {

                    auto key =
                        Catalog::normalize(genre);

                    if (key.empty())
                        continue;

                    auto& ids = byGenre[key];

                    if (ids.empty() ||
                        ids.back() != game.id) {

                        ids.push_back(game.id);
                    }
                }

                if (game.isHorror)
                    horrorGames.push_back(game.id);
            }

            database = &source;

            return true;
        }

        const Catalog::Game* find(
            int id
        ) const {

            if (!database)
                return nullptr;

            auto it = byId.find(id);

            if (it == byId.end())
                return nullptr;

            const auto& games =
                database->all();

            if (it->second >= games.size())
                return nullptr;

            const auto& game =
                games[it->second];

            if (game.id != id)
                return nullptr;

            return &game;
        }

        const std::vector<int>& genre(
            const std::string& name
        ) const {

            static const std::vector<int> empty;

            auto it = byGenre.find(
                Catalog::normalize(name)
            );

            return it == byGenre.end()
                ? empty
                : it->second;
        }

        const std::vector<int>& horror() const {

            return horrorGames;
        }

        size_t count() const {

            return byId.size();
        }

        bool ready() const {

            return database != nullptr;
        }
    };
}
