#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>
#include <unordered_set>
#include <unordered_map>
#include <cmath>

#include "catalog.hpp"
#include "library.hpp"
#include "player_data.hpp"
#include "navigation.hpp"

namespace CatalogV1 {

    enum Sort {

        Default = 0,
        Alphabetical,
        Newest,
        Oldest,
        RawgRating,
        PersonalRating,
        Playtime,
        RecentlyViewed,

        SortCount
    };

    inline const char* sortName(int sort) {

        switch (sort) {

            case Alphabetical:
                return Locale::get(Locale::Key::Title);

            case Newest:
                return Locale::get(Locale::Key::Newest_first);

            case Oldest:
                return Locale::get(Locale::Key::Oldest_first);

            case RawgRating:
                return Locale::get(Locale::Key::RAWG_rating);

            case PersonalRating:
                return Locale::get(Locale::Key::My_rating);

            case Playtime:
                return Locale::get(Locale::Key::Play_time);

            case RecentlyViewed:
                return Locale::get(Locale::Key::Recently_viewed);

            default:
                return Locale::get(Locale::Key::Default);
        }
    }

    struct Filters {

        std::string query;

        std::vector<std::string> genres;

        int yearFrom = 0;
        int yearTo = 0;

        float minimumRating = 0.0f;

        int status = -1;

        bool horrorOnly = false;
        bool favoritesOnly = false;
        bool unratedOnly = false;
        bool allGenres = false;

        int sort = Default;

        void reset() {

            *this = Filters{};
        }

        bool hasGenre(
            const std::string& genre
        ) const {

            auto key =
                Catalog::normalize(genre);

            for (const auto& g : genres) {

                if (Catalog::normalize(g) == key)
                    return true;
            }

            return false;
        }

        void toggleGenre(
            const std::string& genre
        ) {

            auto key =
                Catalog::normalize(genre);

            auto it = std::find_if(
                genres.begin(),
                genres.end(),

                [&key](const std::string& g) {

                    return Catalog::normalize(g)
                        == key;
                }
            );

            if (it == genres.end()) {

                genres.push_back(genre);

            } else {

                genres.erase(it);
            }
        }

        int activeCount() const {

            int count = 0;

            if (!query.empty()) count++;
            if (!genres.empty()) count++;
            if (yearFrom > 0) count++;
            if (yearTo > 0) count++;
            if (minimumRating > 0) count++;
            if (status >= 0) count++;
            if (horrorOnly) count++;
            if (favoritesOnly) count++;
            if (unratedOnly) count++;

            return count;
        }
    };

    inline std::string searchKey(
        const std::string& value
    ) {

        std::string text =
            Catalog::normalize(value);

        std::string result;

        result.reserve(text.size());

        bool space = false;

        for (unsigned char c : text) {

            if (c == ' ' ||
                c == '-' ||
                c == '_' ||
                c == ':' ||
                c == '.' ||
                c == '\'' ||
                c == '\t') {

                if (!result.empty())
                    space = true;

                continue;
            }

            if (space) {

                result += ' ';
                space = false;
            }

            result += static_cast<char>(c);
        }

        return result;
    }

    inline std::vector<std::string> words(
        const std::string& query
    ) {

        std::vector<std::string> result;

        std::string current;

        for (char c : searchKey(query)) {

            if (c == ' ') {

                if (!current.empty()) {

                    result.push_back(current);
                    current.clear();
                }

            } else {

                current += c;
            }
        }

        if (!current.empty())
            result.push_back(current);

        return result;
    }

    inline std::string buildSearchText(
        const Catalog::Game& game
    ) {

        std::string text =
            searchKey(game.name);

        for (const auto& genre : game.genres) {

            text += ' ';
            text += searchKey(genre);
        }

        for (const auto& tag : game.tags) {

            text += ' ';
            text += searchKey(tag);
        }

        return text;
    }

    inline bool matchesSearchText(
        const std::string& text,
        const std::vector<std::string>& tokens
    ) {

        for (const auto& token : tokens) {

            if (text.find(token) ==
                std::string::npos)
                return false;
        }

        return true;
    }

    inline bool matchesQuery(
        const Catalog::Game& game,
        const std::vector<std::string>& tokens
    ) {

        if (tokens.empty())
            return true;

        return matchesSearchText(
            buildSearchText(game),
            tokens
        );
    }

    inline bool matchesGenres(
        const Catalog::Game& game,
        const Filters& filters
    ) {

        if (filters.genres.empty())
            return true;

        int matched = 0;

        for (const auto& wanted :
             filters.genres) {

            auto key =
                Catalog::normalize(wanted);

            for (const auto& genre :
                 game.genres) {

                if (Catalog::normalize(genre)
                    == key) {

                    matched++;
                    break;
                }
            }
        }

        if (filters.allGenres) {

            return matched ==
                static_cast<int>(
                    filters.genres.size()
                );
        }

        return matched > 0;
    }

    struct SearchEntry {

        std::string text;

        std::vector<std::string> genres;
    };

    class State {

        std::unordered_map<
            int, SearchEntry
        > searchIndex;

        bool matchesIndexedGenres(
            const SearchEntry& entry,
            const std::vector<std::string>& wanted
        ) const {

            if (wanted.empty())
                return true;

            int matched = 0;

            for (const auto& key : wanted) {

                if (std::find(
                    entry.genres.begin(),
                    entry.genres.end(),
                    key
                ) != entry.genres.end()) {

                    matched++;
                }
            }

            if (filters.allGenres) {

                return matched ==
                    static_cast<int>(
                        wanted.size()
                    );
            }

            return matched > 0;
        }

    public:

        Filters filters;

        Navigation::Grid grid;

        std::vector<std::string> genres;

        std::vector<const Catalog::Game*> games;

        bool filterMenuOpen = false;

        int filterSelected = 0;
        int genreSelected = 0;

        int minYear = 0;
        int maxYear = 0;

        void init(
            const Catalog::Database& database
        ) {

            genres.clear();

            searchIndex.clear();

            searchIndex.reserve(
                database.count()
            );

            minYear = 0;
            maxYear = 0;

            std::unordered_set<std::string> seen;

            for (const auto& game :
                 database.all()) {

                auto& indexed =
                    searchIndex[game.id];

                indexed.text =
                    buildSearchText(game);

                indexed.genres.reserve(
                    game.genres.size()
                );

                for (const auto& genre :
                     game.genres) {

                    indexed.genres.push_back(
                        Catalog::normalize(genre)
                    );
                }

                if (game.year > 0) {

                    if (minYear == 0 ||
                        game.year < minYear)
                        minYear = game.year;

                    maxYear = std::max(
                        maxYear, game.year
                    );
                }

                for (const auto& genre :
                     game.genres) {

                    if (genre.empty())
                        continue;

                    auto key =
                        Catalog::normalize(genre);

                    if (seen.insert(key).second)
                        genres.push_back(genre);
                }
            }

            std::sort(
                genres.begin(),
                genres.end(),

                [](const std::string& a,
                   const std::string& b) {

                    return Catalog::normalize(a)
                        < Catalog::normalize(b);
                }
            );
        }

        void rebuild(
            const Catalog::Database& database,
            const Lib::Store& library,
            const PlayerData::Store& player,
            int columns
        ) {

            int previousId = 0;

            if (current())
                previousId = current()->id;

            games.clear();

            games.reserve(database.count());

            auto tokens = words(filters.query);

            std::vector<std::string> wanted;

            wanted.reserve(
                filters.genres.size()
            );

            for (const auto& genre :
                 filters.genres) {

                wanted.push_back(
                    Catalog::normalize(genre)
                );
            }

            bool needsSearch =
                !tokens.empty() ||
                !wanted.empty();

            for (const auto& game :
                 database.all()) {

                if (filters.horrorOnly &&
                    !game.isHorror)
                    continue;

                if (filters.yearFrom > 0 &&
                    game.year < filters.yearFrom)
                    continue;

                if (filters.yearTo > 0 &&
                    (game.year <= 0 ||
                     game.year > filters.yearTo))
                    continue;

                if (filters.minimumRating > 0 &&
                    (!std::isfinite(game.rating) ||
                     game.rating <
                        filters.minimumRating))
                    continue;

                if (needsSearch) {

                    auto it =
                        searchIndex.find(game.id);

                    if (it != searchIndex.end()) {

                        if (!matchesSearchText(
                            it->second.text,
                            tokens
                        ))
                            continue;

                        if (!matchesIndexedGenres(
                            it->second,
                            wanted
                        ))
                            continue;

                    } else {

                        if (!matchesQuery(
                            game, tokens
                        ))
                            continue;

                        if (!matchesGenres(
                            game, filters
                        ))
                            continue;
                    }
                }

                if (
                    filters.status >= 0 ||
                    filters.favoritesOnly ||
                    filters.unratedOnly
                ) {

                    auto entry =
                        library.get(game.id);

                    if (filters.status >= 0 &&
                        entry.status != filters.status)
                        continue;

                    if (filters.favoritesOnly &&
                        !entry.favorite)
                        continue;

                    if (filters.unratedOnly &&
                        entry.rating > 0)
                        continue;
                }

                games.push_back(&game);
            }

            if (filters.sort != Default) {

                std::stable_sort(
                    games.begin(),
                    games.end(),

                    [&](const Catalog::Game* a,
                        const Catalog::Game* b) {

                        switch (filters.sort) {

                            case Alphabetical:

                                if (a->searchName !=
                                    b->searchName)
                                    return a->searchName
                                        < b->searchName;

                                break;

                            case Newest:

                                if (a->year != b->year)
                                    return a->year >
                                        b->year;

                                break;

                            case Oldest:

                                if (a->year == 0 &&
                                    b->year != 0)
                                    return false;

                                if (b->year == 0 &&
                                    a->year != 0)
                                    return true;

                                if (a->year != b->year)
                                    return a->year <
                                        b->year;

                                break;

                            case RawgRating: {

                                float first =
                                    std::isfinite(a->rating)
                                    ? a->rating : 0.0f;

                                float second =
                                    std::isfinite(b->rating)
                                    ? b->rating : 0.0f;

                                if (first != second)
                                    return first > second;

                                break;
                            }

                            case PersonalRating: {

                                auto first =
                                    library.entries.find(
                                        a->id
                                    );

                                auto second =
                                    library.entries.find(
                                        b->id
                                    );

                                int ra =
                                    first == library.entries.end()
                                    ? 0 : first->second.rating;

                                int rb =
                                    second == library.entries.end()
                                    ? 0 : second->second.rating;

                                if (ra != rb)
                                    return ra > rb;

                                break;
                            }

                            case Playtime: {

                                int first =
                                    player.get(a->id).minutes;

                                int second =
                                    player.get(b->id).minutes;

                                if (first != second)
                                    return first > second;

                                break;
                            }

                            case RecentlyViewed: {

                                auto first =
                                    player.get(a->id).lastViewed;

                                auto second =
                                    player.get(b->id).lastViewed;

                                if (first != second)
                                    return first > second;

                                break;
                            }
                        }

                        return a->id < b->id;
                    }
                );
            }

            grid.configure(
                static_cast<int>(games.size()),
                columns,
                2
            );

            if (previousId > 0) {

                for (int i = 0;
                     i < static_cast<int>(games.size());
                     i++) {

                    if (games[i]->id == previousId) {

                        grid.selected = i;
                        break;
                    }
                }
            }

            grid.updateScroll();
        }

        void resetPosition() {

            grid.reset();
        }

        void nextSort() {

            filters.sort =
                (filters.sort + 1) % SortCount;
        }

        const Catalog::Game* get(
            int index
        ) const {

            if (index < 0 ||
                index >= static_cast<int>(
                    games.size()
                ))
                return nullptr;

            return games[index];
        }

        const Catalog::Game* current() const {

            return get(grid.selected);
        }

        int count() const {

            return static_cast<int>(
                games.size()
            );
        }
    };
}
