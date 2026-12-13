#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <unordered_set>

#include "catalog.hpp"

namespace CatalogView {

    enum Sort {
        Default = 0,
        Name = 1,
        Newest = 2,
        Oldest = 3,
        Rating = 4
    };

    inline const char* sortName(int sort) {

        switch (sort) {
            case Name:
                return "По названию";
            case Newest:
                return "Сначала новые";
            case Oldest:
                return "Сначала старые";
            case Rating:
                return "По рейтингу";
            default:
                return "По умолчанию";
        }
    }

    struct State {

        std::string query;
        std::string genre;

        int sort = Default;

        bool horrorOnly = false;

        std::vector<std::string> genres;

        std::vector<const Catalog::Game*> games;

        void init(const Catalog::Database& database) {

            genres.clear();

            std::unordered_set<std::string> seen;

            for (const auto& game : database.all()) {

                for (const auto& value : game.genres) {

                    if (value.empty())
                        continue;

                    std::string key =
                        Catalog::normalize(value);

                    if (seen.insert(key).second)
                        genres.push_back(value);
                }
            }

            std::sort(
                genres.begin(),
                genres.end(),
                [](const std::string& a,
                   const std::string& b) {

                    return Catalog::normalize(a) <
                           Catalog::normalize(b);
                }
            );

            genres.insert(genres.begin(), "Все жанры");

            rebuild(database);
        }

        void rebuild(
            const Catalog::Database& database
        ) {

            games.clear();

            games.reserve(database.count());

            std::string search =
                Catalog::normalize(query);

            std::string wanted =
                Catalog::normalize(genre);

            for (const auto& game : database.all()) {

                if (horrorOnly && !game.isHorror)
                    continue;

                if (!search.empty() &&
                    game.searchName.find(search) ==
                        std::string::npos) {

                    continue;
                }

                if (!wanted.empty()) {

                    bool found = false;

                    for (const auto& g : game.genres) {

                        if (Catalog::normalize(g) ==
                            wanted) {

                            found = true;
                            break;
                        }
                    }

                    if (!found)
                        continue;
                }

                games.push_back(&game);
            }

            if (sort == Default)
                return;

            std::stable_sort(
                games.begin(),
                games.end(),

                [this](
                    const Catalog::Game* a,
                    const Catalog::Game* b
                ) {

                    switch (sort) {

                        case Name:

                            if (a->searchName !=
                                b->searchName) {

                                return a->searchName <
                                       b->searchName;
                            }

                            break;

                        case Newest:

                            if (a->year != b->year)
                                return a->year > b->year;

                            break;

                        case Oldest:

                            if (a->year == 0 &&
                                b->year != 0)
                                return false;

                            if (b->year == 0 &&
                                a->year != 0)
                                return true;

                            if (a->year != b->year)
                                return a->year < b->year;

                            break;

                        case Rating:

                            if (a->rating != b->rating)
                                return a->rating > b->rating;

                            break;
                    }

                    return a->id < b->id;
                }
            );
        }

        void setQuery(
            const std::string& value,
            const Catalog::Database& database
        ) {

            query = value;

            rebuild(database);
        }

        void setGenre(
            int index,
            const Catalog::Database& database
        ) {

            if (index <= 0 ||
                index >= static_cast<int>(genres.size())) {

                genre.clear();

            } else {

                genre = genres[index];
            }

            rebuild(database);
        }

        void setSort(
            int value,
            const Catalog::Database& database
        ) {

            sort = std::clamp(value, 0, 4);

            rebuild(database);
        }

        void nextSort(
            const Catalog::Database& database
        ) {

            setSort((sort + 1) % 5, database);
        }

        void toggleHorror(
            const Catalog::Database& database
        ) {

            horrorOnly = !horrorOnly;

            rebuild(database);
        }

        void reset(
            const Catalog::Database& database
        ) {

            query.clear();
            genre.clear();

            horrorOnly = false;
            sort = Default;

            rebuild(database);
        }

        const Catalog::Game* get(int index) const {

            if (index < 0 ||
                index >= static_cast<int>(games.size())) {

                return nullptr;
            }

            return games[index];
        }

        int count() const {

            return static_cast<int>(games.size());
        }

        const char* currentGenre() const {

            return genre.empty()
                ? "Все жанры"
                : genre.c_str();
        }

        int genreIndex() const {

            if (genre.empty())
                return 0;

            for (size_t i = 1; i < genres.size(); i++) {

                if (genres[i] == genre)
                    return static_cast<int>(i);
            }

            return 0;
        }
    };
}
