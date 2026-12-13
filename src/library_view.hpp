
#pragma once

#include <vector>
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

    struct State {

        int filter = All;
        int selected = 0;
        int scrollRow = 0;

        bool gridFocused = false;

        std::vector<const Catalog::Game*> games;

        void rebuild(
            const Catalog::Database& database,
            const Lib::Store& store
        ) {

            games.clear();

            for (const auto& game : database.all()) {

                Lib::Entry entry = store.get(game.id);

                bool include = false;

                switch (filter) {

                    case All:
                        include = entry.status != 0 ||
                                  entry.favorite;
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

            std::sort(
                games.begin(),
                games.end(),
                [&store](
                    const Catalog::Game* a,
                    const Catalog::Game* b
                ) {

                    auto first = store.get(a->id);
                    auto second = store.get(b->id);

                    if (first.updatedAt != second.updatedAt)
                        return first.updatedAt >
                               second.updatedAt;

                    return a->id < b->id;
                }
            );

            if (games.empty()) {
                selected = 0;
                scrollRow = 0;
                gridFocused = false;
            } else {
                selected = std::max(
                    0,
                    std::min(
                        selected,
                        static_cast<int>(games.size()) - 1
                    )
                );
            }
        }

        void setFilter(
            int value,
            const Catalog::Database& database,
            const Lib::Store& store
        ) {

            filter = std::max(0, std::min(value, 5));

            selected = 0;
            scrollRow = 0;
            gridFocused = false;

            rebuild(database, store);
        }

        void updateScroll(int columns) {

            if (columns <= 0 || games.empty()) {
                selected = 0;
                scrollRow = 0;
                return;
            }

            selected = std::max(
                0,
                std::min(
                    selected,
                    static_cast<int>(games.size()) - 1
                )
            );

            int row = selected / columns;

            if (row < scrollRow)
                scrollRow = row;

            if (row >= scrollRow + 2)
                scrollRow = row - 1;

            int totalRows =
                (static_cast<int>(games.size()) +
                 columns - 1) / columns;

            scrollRow = std::max(
                0,
                std::min(
                    scrollRow,
                    std::max(0, totalRows - 2)
                )
            );
        }

        void move(int direction, int columns) {

            if (!gridFocused || games.empty())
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
    };

    inline const char* filterName(int filter) {

        switch (filter) {
            case All:       return "Все";
            case Planned:   return "В планах";
            case Playing:   return "Играю";
            case Completed: return "Прошёл";
            case Dropped:   return "Бросил";
            case Favorites: return "Избранное";
            default:        return "";
        }
    }

    inline const char* statusName(int status) {

        switch (status) {
            case 1: return "В планах";
            case 2: return "Играю";
            case 3: return "Прошёл";
            case 4: return "Бросил";
            default: return "";
        }
    }
}
