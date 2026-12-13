#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>

#include "catalog_v1.hpp"
#include "design.hpp"
#include "navigation.hpp"
#include "views_home_v1.hpp"

namespace CatalogScreenV1 {

    constexpr int FILTER_COUNT = 12;

    inline const char* statusName(int status) {

        switch (status) {

            case 0: return "Без статуса";
            case 1: return "В планах";
            case 2: return "Играю";
            case 3: return "Прошёл";
            case 4: return "Бросил";

            default: return "Все игры";
        }
    }

    inline const char* toggleName(bool value) {

        return value ? "Да" : "Нет";
    }

    inline std::string yearName(int year) {

        return year > 0
            ? std::to_string(year)
            : "Любой";
    }

    inline std::string ratingName(float rating) {

        if (rating <= 0.0f)
            return "Любой";

        char buffer[32];

        std::snprintf(
            buffer,
            sizeof(buffer),
            "%.1f / 5",
            static_cast<double>(rating)
        );

        return buffer;
    }

    struct State {

        bool genreMenuOpen = false;

        int genreSelected = 0;
        int genreScroll = 0;

        void updateGenres(int count) {

            if (count <= 0) {

                genreSelected = 0;
                genreScroll = 0;

                return;
            }

            genreSelected = std::clamp(
                genreSelected,
                0,
                count - 1
            );

            if (genreSelected < genreScroll)
                genreScroll = genreSelected;

            if (genreSelected >= genreScroll + 9)
                genreScroll = genreSelected - 8;

            genreScroll = std::clamp(
                genreScroll,
                0,
                std::max(0, count - 9)
            );
        }

        void moveGenre(int delta, int count) {

            genreSelected += delta;

            updateGenres(count);
        }
    };

    inline void drawFilterRow(
        Scene2D& scene,
        Renderer::Rectangle r,
        const std::string& label,
        const std::string& value,
        bool focused,
        const Design::Theme& theme
    ) {

        Color bg = focused
            ? theme.accent
            : theme.card;

        rectangle(scene, r, bg);

        int labelWidth = r.width * 52 / 100;

        smallFont.draw(
            scene,
            label.c_str(),
            r.x + 18,
            r.y + 35,
            theme.text,
            bg,
            labelWidth - 24
        );

        smallFont.draw(
            scene,
            value.c_str(),
            r.x + labelWidth,
            r.y + 35,
            focused
                ? theme.text
                : theme.highlight,
            bg,
            r.width - labelWidth - 18
        );
    }

    inline void drawGenreMenu(
        Scene2D& scene,
        const CatalogV1::State& catalog,
        const State& state,
        const Navigation::Layout& layout,
        const Design::Theme& theme
    ) {

        int w = std::min(
            1000,
            layout.contentWidth() - 40
        );

        int x = layout.contentX() +
            (layout.contentWidth() - w) / 2;

        int y = 110;

        rectangle(
            scene,
            {x - 3, y - 3, w + 6, 866},
            theme.border
        );

        rectangle(
            scene,
            {x, y, w, 860},
            theme.sidebar
        );

        titleFont.draw(
            scene,
            "Выбор жанров",
            x + 30,
            y + 65,
            theme.text,
            theme.sidebar,
            w - 60
        );

        std::string info =
            "Выбрано: " +
            std::to_string(
                catalog.filters.genres.size()
            );

        smallFont.draw(
            scene,
            info.c_str(),
            x + 30,
            y + 105,
            theme.secondary,
            theme.sidebar,
            w - 60
        );

        for (int i = 0; i < 9; i++) {

            int index =
                state.genreScroll + i;

            if (index >= static_cast<int>(
                catalog.genres.size()
            ))
                break;

            const auto& genre =
                catalog.genres[index];

            bool checked =
                catalog.filters.hasGenre(genre);

            drawFilterRow(
                scene,
                {
                    x + 30,
                    y + 130 + i * 70,
                    w - 60,
                    60
                },
                genre,
                checked ? "[X]" : "[ ]",
                index == state.genreSelected,
                theme
            );
        }

        smallFont.drawCentered(
            scene,
            "X: выбрать | O: назад",
            x,
            y + 815,
            w,
            theme.secondary,
            theme.sidebar
        );
    }

    inline void drawFilters(
        Scene2D& scene,
        const CatalogV1::State& catalog,
        const Navigation::Layout& layout,
        const Design::Theme& theme
    ) {

        int w = std::min(
            1100,
            layout.contentWidth() - 40
        );

        int x = layout.contentX() +
            (layout.contentWidth() - w) / 2;

        int y = 90;

        rectangle(
            scene,
            {x - 3, y - 3, w + 6, 886},
            theme.border
        );

        rectangle(
            scene,
            {x, y, w, 880},
            theme.sidebar
        );

        titleFont.draw(
            scene,
            "Фильтры каталога",
            x + 30,
            y + 60,
            theme.text,
            theme.sidebar,
            w - 60
        );

        const auto& f = catalog.filters;

        std::string labels[FILTER_COUNT] = {

            "Жанры",
            "Совпадение жанров",
            "Год выпуска от",
            "Год выпуска до",
            "Минимальный рейтинг",
            "Статус игры",
            "Только хорроры",
            "Только избранные",
            "Без личной оценки",
            "Сортировка",
            "Сбросить фильтры",
            "Показать игры"
        };

        std::string values[FILTER_COUNT] = {

            f.genres.empty()
                ? "Все"
                : std::to_string(f.genres.size()),

            f.allGenres
                ? "Все выбранные"
                : "Любой выбранный",

            yearName(f.yearFrom),
            yearName(f.yearTo),

            ratingName(f.minimumRating),

            statusName(f.status),

            toggleName(f.horrorOnly),
            toggleName(f.favoritesOnly),
            toggleName(f.unratedOnly),

            CatalogV1::sortName(f.sort),

            "",
            ""
        };

        for (int i = 0;
             i < FILTER_COUNT;
             i++) {

            drawFilterRow(
                scene,
                {
                    x + 30,
                    y + 85 + i * 62,
                    w - 60,
                    54
                },
                labels[i],
                values[i],
                catalog.filterSelected == i,
                theme
            );
        }

        smallFont.drawCentered(
            scene,
            "X: выбрать | Стрелки: изменить | O: назад",
            x,
            y + 855,
            w,
            theme.secondary,
            theme.sidebar
        );
    }

    inline void draw(
        Scene2D& scene,
        const CatalogV1::State& catalog,
        const State& state,
        const Navigation::Layout& layout,
        const Design::State& design,
        size_t totalGames
    ) {

        const auto& theme = design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            "Каталог",
            x,
            85,
            theme.text,
            theme.background,
            w
        );

        auto search = layout.search();

        int filterWidth = 250;

        Renderer::Rectangle searchBox = {
            search.x,
            search.y,
            search.width - filterWidth - 20,
            search.height
        };

        rectangle(
            scene,
            searchBox,
            theme.card
        );

        std::string query =
            catalog.filters.query.empty()
                ? "Triangle: поиск игр..."
                : catalog.filters.query;

        regularFont.draw(
            scene,
            query.c_str(),
            searchBox.x + 20,
            searchBox.y + 43,
            catalog.filters.query.empty()
                ? theme.muted
                : theme.text,
            theme.card,
            searchBox.width - 40
        );

        std::string filterLabel =
            "Фильтры (" +
            std::to_string(
                catalog.filters.activeCount()
            ) +
            ")";

        HomeV1::drawButton(
            scene,
            {
                search.x +
                    search.width - filterWidth,
                search.y,
                filterWidth,
                search.height
            },
            filterLabel.c_str(),
            catalog.filterMenuOpen,
            theme
        );

        std::string summary =
            "Найдено: " +
            std::to_string(catalog.count()) +
            " / " +
            std::to_string(totalGames) +
            " | " +
            CatalogV1::sortName(
                catalog.filters.sort
            );

        smallFont.draw(
            scene,
            summary.c_str(),
            x,
            230,
            theme.secondary,
            theme.background,
            w
        );

        if (catalog.games.empty()) {

            regularFont.drawCentered(
                scene,
                "Игры не найдены",
                x,
                490,
                w,
                theme.text,
                theme.background
            );

            smallFont.drawCentered(
                scene,
                "Измени запрос или сбрось фильтры",
                x,
                545,
                w,
                theme.muted,
                theme.background
            );

        } else {

            int first =
                catalog.grid.firstVisible();

            int visible =
                catalog.grid.visibleCount();

            for (int i = 0; i < visible; i++) {

                int index = first + i;

                const auto* game =
                    catalog.get(index);

                if (!game)
                    continue;

                HomeV1::drawCover(
                    scene,
                    layout.cover(i),
                    game,
                    index == catalog.grid.selected &&
                        !catalog.filterMenuOpen,
                    theme,
                    design.selection.value
                );
            }

            const auto* current =
                catalog.current();

            if (current) {

                std::string info =
                    current->name;

                if (current->year > 0) {

                    info += " | ";

                    info += std::to_string(
                        current->year
                    );
                }

                smallFont.draw(
                    scene,
                    info.c_str(),
                    x,
                    980,
                    theme.secondary,
                    theme.background,
                    w
                );
            }
        }

        if (catalog.filterMenuOpen) {

            drawFilters(
                scene,
                catalog,
                layout,
                theme
            );

            if (state.genreMenuOpen) {

                drawGenreMenu(
                    scene,
                    catalog,
                    state,
                    layout,
                    theme
                );
            }
        }
    }
}
