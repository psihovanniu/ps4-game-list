#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>

#include "library.hpp"
#include "player_data.hpp"
#include "navigation.hpp"
#include "design.hpp"
#include "views_home_v1.hpp"

namespace LibraryV1 {

    enum Category {

        All = 0,
        Planned,
        Playing,
        Completed,
        Dropped,
        Favorites,
        Rated,

        CategoryCount
    };

    enum Sort {

        RecentlyUpdated = 0,
        Alphabetical,
        PersonalRating,
        Playtime,
        ReleaseYear,

        SortCount
    };

    inline const char* categoryName(int category) {

        switch (category) {

            case Planned: return Locale::get(Locale::Key::Planned);
            case Playing: return Locale::get(Locale::Key::Playing);
            case Completed: return Locale::get(Locale::Key::Completed);
            case Dropped: return Locale::get(Locale::Key::Dropped);
            case Favorites: return Locale::get(Locale::Key::Favorites);
            case Rated: return Locale::get(Locale::Key::Rated);

            default: return Locale::get(Locale::Key::All);
        }
    }

    inline const char* sortName(int sort) {

        switch (sort) {

            case Alphabetical:
                return Locale::get(Locale::Key::Title);

            case PersonalRating:
                return Locale::get(Locale::Key::My_rating);

            case Playtime:
                return Locale::get(Locale::Key::Play_time);

            case ReleaseYear:
                return Locale::get(Locale::Key::Release_year);

            default:
                return Locale::get(Locale::Key::Recently_updated);
        }
    }

    inline bool matches(
        const Lib::Entry& entry,
        int category
    ) {

        switch (category) {

            case Planned:
                return entry.status == 1;

            case Playing:
                return entry.status == 2;

            case Completed:
                return entry.status == 3;

            case Dropped:
                return entry.status == 4;

            case Favorites:
                return entry.favorite;

            case Rated:
                return entry.rating > 0;

            default:

                return entry.status != 0 ||
                    entry.favorite ||
                    entry.rating > 0 ||
                    !entry.notes.empty();
        }
    }

    struct State {

        int category = All;
        int sort = RecentlyUpdated;

        Navigation::Grid grid;

        std::vector<const Catalog::Game*> games;

        void rebuild(
            const Catalog::Database& database,
            const Lib::Store& library,
            const PlayerData::Store& player,
            int columns
        ) {

            int previousId = current()
                ? current()->id : 0;

            games.clear();

            for (const auto& game :
                 database.all()) {

                auto entry =
                    library.get(game.id);

                if (matches(entry, category))
                    games.push_back(&game);
            }

            std::stable_sort(
                games.begin(),
                games.end(),

                [&](const Catalog::Game* a,
                    const Catalog::Game* b) {

                    auto first =
                        library.get(a->id);

                    auto second =
                        library.get(b->id);

                    switch (sort) {

                        case Alphabetical:

                            if (a->searchName !=
                                b->searchName)
                                return a->searchName
                                    < b->searchName;

                            break;

                        case PersonalRating:

                            if (first.rating !=
                                second.rating)
                                return first.rating
                                    > second.rating;

                            break;

                        case Playtime: {

                            int ta =
                                player.get(a->id)
                                    .minutes;

                            int tb =
                                player.get(b->id)
                                    .minutes;

                            if (ta != tb)
                                return ta > tb;

                            break;
                        }

                        case ReleaseYear:

                            if (a->year != b->year)
                                return a->year >
                                    b->year;

                            break;

                        default:

                            if (first.updatedAt !=
                                second.updatedAt)
                                return first.updatedAt
                                    > second.updatedAt;

                            break;
                    }

                    return a->id < b->id;
                }
            );

            grid.configure(
                static_cast<int>(games.size()),
                columns,
                2
            );

            if (previousId > 0) {

                for (int i = 0;
                     i < static_cast<int>(
                         games.size()
                     );
                     i++) {

                    if (games[i]->id == previousId) {

                        grid.selected = i;
                        break;
                    }
                }
            }

            grid.updateScroll();
        }

        void nextCategory(int direction = 1) {

            int step =
                direction < 0 ? -1 : 1;

            category =
                (category + step + CategoryCount)
                % CategoryCount;

            games.clear();
            grid.reset();
        }

        void nextSort() {

            sort = (sort + 1) % SortCount;
        }

        const Catalog::Game* current() const {

            if (grid.selected < 0 ||
                grid.selected >=
                static_cast<int>(games.size()))
                return nullptr;

            return games[grid.selected];
        }
    };

    inline void drawRatingBadge(
        Scene2D& scene,
        Renderer::Rectangle r,
        int rating,
        const Design::Theme& theme
    ) {

        if (rating <= 0)
            return;

        Renderer::Rectangle badge = {

            r.x + r.width - 75,
            r.y + r.height - 42,
            75,
            42
        };

        rectangle(
            scene,
            badge,
            theme.sidebar
        );

        std::string text =
            std::to_string(rating) + "/10";

        smallFont.drawCentered(
            scene,
            text.c_str(),
            badge.x,
            badge.y + 29,
            badge.width,
            theme.highlight,
            theme.sidebar
        );
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Lib::Store& library,
        const PlayerData::Store& player,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme = design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            Locale::get(Locale::Key::My_library),
            x, 85,
            theme.text,
            theme.background,
            w
        );

        int gap = 12;

        int width =
            (w - gap * (CategoryCount - 1))
            / CategoryCount;

        for (int i = 0;
             i < CategoryCount;
             i++) {

            HomeV1::drawButton(
                scene,
                {
                    x + i * (width + gap),
                    120,
                    width,
                    60
                },
                categoryName(i),
                state.category == i,
                theme
            );
        }

        std::string summary =
            Locale::get(Locale::Key::Games_152) +
            std::to_string(state.games.size()) +
            " | " +
            sortName(state.sort);

        smallFont.draw(
            scene,
            summary.c_str(),
            x, 230,
            theme.secondary,
            theme.background,
            w
        );

        if (state.games.empty()) {

            regularFont.drawCentered(
                scene,
                Locale::get(Locale::Key::No_games_here_yet),
                x, 490, w,
                theme.text,
                theme.background
            );

            smallFont.drawCentered(
                scene,
                Locale::get(Locale::Key::Add_games_from_the_catalog),
                x, 545, w,
                theme.muted,
                theme.background
            );

        } else {

            int first =
                state.grid.firstVisible();

            int visible =
                state.grid.visibleCount();

            for (int i = 0;
                 i < visible;
                 i++) {

                int index = first + i;

                if (index >=
                    static_cast<int>(
                        state.games.size()
                    ))
                    break;

                const auto* game =
                    state.games[index];

                auto r = layout.cover(i);

                HomeV1::drawCover(
                    scene,
                    r,
                    game,
                    index == state.grid.selected,
                    theme,
                    design.selection.value
                );

                auto entry =
                    library.get(game->id);

                drawRatingBadge(
                    scene,
                    r,
                    entry.rating,
                    theme
                );
            }

            const auto* game =
                state.current();

            if (game) {

                auto info =
                    player.get(game->id);

                std::string label =
                    game->name;

                if (info.minutes > 0) {

                    label += " | ";

                    label += std::to_string(
                        info.minutes / 60
                    );

                    label += Locale::get(Locale::Key::h);

                    label += std::to_string(
                        info.minutes % 60
                    );

                    label += Locale::get(Locale::Key::min);
                }

                smallFont.draw(
                    scene,
                    label.c_str(),
                    x, 980,
                    theme.secondary,
                    theme.background,
                    w
                );
            }
        }

        rectangle(
            scene,
            layout.footer(),
            theme.sidebar
        );

        smallFont.drawCentered(
            scene,
            Locale::get(Locale::Key::X_Open_Triangle_Category_Square_Sort),
            layout.sidebarWidth(),
            1050,
            1920 - layout.sidebarWidth(),
            theme.text,
            theme.sidebar
        );
    }
}
