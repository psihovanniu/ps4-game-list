#pragma once

#include <vector>
#include <string>
#include <algorithm>

#include "catalog.hpp"
#include "library.hpp"

namespace LibraryView {

    enum Filter {
        All = 0,
        Planned = 1,
        Playing = 2,
        Completed = 3,
        Dropped = 4,
        Favorites = 5
    };

    enum Sort {
        Recent = 0,
        Name = 1,
        PersonalRating = 2,
        ReleaseYear = 3,
        RawgRating = 4
    };

    inline const char* sortName(int sort) {

        switch (sort) {

            case Name:
                return "По названию";

            case PersonalRating:
                return "По моей оценке";

            case ReleaseYear:
                return "По году выпуска";

            case RawgRating:
                return "По рейтингу RAWG";

            default:
                return "Недавно изменённые";
        }
    }

    inline const char* filterName(int filter) {

        switch (filter) {

            case All:
                return "Все";

            case Planned:
                return "В планах";

            case Playing:
                return "Играю";

            case Completed:
                return "Прошёл";

            case Dropped:
                return "Бросил";

            case Favorites:
                return "Избранное";

            default:
                return "";
        }
    }

    inline const char* statusName(int status) {

        switch (status) {

            case 1:
                return "В планах";

            case 2:
                return "Играю";

            case 3:
                return "Прошёл";

            case 4:
                return "Бросил";

            default:
                return "";
        }
    }

    struct State {

        int filter = All;
        int sort = Recent;

        int selected = 0;
        int scrollRow = 0;

        bool gridFocused = false;

        std::vector<const Catalog::Game*> games;

        void rebuild(
            const Catalog::Database& database,
            const Lib::Store& store
        ) {

            int previousId = 0;

            if (selected >= 0 &&
                selected < static_cast<int>(games.size())) {

                previousId = games[selected]->id;
            }

            games.clear();

            games.reserve(store.entries.size());

            sort = std::clamp(
                store.settings.librarySort,
                0, 4
            );

            for (const auto& game : database.all()) {

                auto it = store.entries.find(game.id);

                if (it == store.entries.end())
                    continue;

                const Lib::Entry& entry = it->second;

                bool include = false;

                switch (filter) {

                    case All:

                        include =
                            entry.status != 0 ||
                            entry.favorite ||
                            entry.rating > 0 ||
                            !entry.notes.empty();

                        break;

                    case Favorites:

                        include = entry.favorite;

                        break;

                    default:

                        include = entry.status == filter;

                        break;
                }

                if (include)
                    games.push_back(&game);
            }

            std::stable_sort(
                games.begin(),
                games.end(),

                [this, &store](
                    const Catalog::Game* a,
                    const Catalog::Game* b
                ) {

                    const auto& first =
                        store.entries.at(a->id);

                    const auto& second =
                        store.entries.at(b->id);

                    switch (sort) {

                        case Name:

                            if (a->searchName != b->searchName)
                                return a->searchName <
                                       b->searchName;

                            break;

                        case PersonalRating:

                            if (first.rating != second.rating)
                                return first.rating >
                                       second.rating;

                            break;

                        case ReleaseYear:

                            if (a->year != b->year)
                                return a->year > b->year;

                            break;

                        case RawgRating:

                            if (a->rating != b->rating)
                                return a->rating > b->rating;

                            break;

                        default:

                            if (first.updatedAt != second.updatedAt)
                                return first.updatedAt >
                                       second.updatedAt;

                            break;
                    }

                    return a->id < b->id;
                }
            );

            if (games.empty()) {

                selected = 0;
                scrollRow = 0;
                gridFocused = false;

                return;
            }

            selected = std::clamp(
                selected,
                0,
                static_cast<int>(games.size()) - 1
            );

            if (previousId != 0) {

                for (int i = 0;
                     i < static_cast<int>(games.size());
                     i++) {

                    if (games[i]->id == previousId) {

                        selected = i;
                        break;
                    }
                }
            }
        }

        void setFilter(
            int value,
            const Catalog::Database& database,
            const Lib::Store& store
        ) {

            filter = std::clamp(value, 0, 5);

            games.clear();

            selected = 0;
            scrollRow = 0;
            gridFocused = false;

            rebuild(database, store);
        }

        void setSort(
            int value,
            const Catalog::Database& database,
            Lib::Store& store
        ) {

            sort = std::clamp(value, 0, 4);

            store.settings.librarySort = sort;

            rebuild(database, store);
        }

        void nextSort(
            const Catalog::Database& database,
            Lib::Store& store
        ) {

            setSort(
                (sort + 1) % 5,
                database,
                store
            );
        }

        void updateScroll(int columns) {

            if (columns <= 0 || games.empty()) {

                selected = 0;
                scrollRow = 0;

                return;
            }

            selected = std::clamp(
                selected,
                0,
                static_cast<int>(games.size()) - 1
            );

            int row = selected / columns;

            if (row < scrollRow)
                scrollRow = row;

            if (row >= scrollRow + 2)
                scrollRow = row - 1;

            int totalRows =
                (static_cast<int>(games.size()) +
                 columns - 1) / columns;

            scrollRow = std::clamp(
                scrollRow,
                0,
                std::max(0, totalRows - 2)
            );
        }

        void move(
            int direction,
            int columns
        ) {

            if (!gridFocused ||
                games.empty() ||
                columns <= 0)
                return;

            selected += direction;

            updateScroll(columns);
        }

        const Catalog::Game* current() const {

            if (selected < 0 ||
                selected >= static_cast<int>(games.size()))
                return nullptr;

            return games[selected];
        }

        int count() const {

            return static_cast<int>(games.size());
        }

        const char* currentSort() const {

            return sortName(sort);
        }
    };
}
