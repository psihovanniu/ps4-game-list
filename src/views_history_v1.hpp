#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <ctime>

#include "player_data.hpp"
#include "navigation.hpp"
#include "design.hpp"
#include "views_home_v1.hpp"

namespace HistoryV1 {

    enum Section {
        Recent = 0,
        Completed,
        Activity,
        SectionCount
    };

    constexpr int VISIBLE_ROWS = 6;

    struct Item {

        int gameId = 0;

        std::string title;
        std::string description;

        long long timestamp = 0;
    };

    inline std::string formatDate(
        long long timestamp
    ) {

        if (timestamp <= 0)
            return "Дата неизвестна";

        std::time_t value =
            static_cast<std::time_t>(
                timestamp
            );

        std::tm* date =
            std::localtime(&value);

        if (!date || date->tm_year < 100)
            return "Дата неизвестна";

        char buffer[64]{};

        if (!std::strftime(
            buffer,
            sizeof(buffer),
            "%d.%m.%Y %H:%M",
            date
        ))
            return "Дата неизвестна";

        return buffer;
    }

    inline std::string actionName(
        const std::string& action
    ) {

        if (action == "completed")
            return "Игра пройдена";

        if (action == "playtime")
            return "Обновлено игровое время";

        if (action == "rating")
            return "Изменена оценка";

        if (action == "notes")
            return "Изменена заметка";

        if (action == "favorite")
            return "Изменено избранное";

        if (action == "status")
            return "Изменён статус";

        if (action == "viewed")
            return "Открыта страница игры";

        if (action == "collection_created")
            return "Создана коллекция";

        if (action == "collection_deleted")
            return "Удалена коллекция";

        if (action == "collection_renamed")
            return "Переименована коллекция";

        if (action == "backup")
            return "Создана резервная копия";

        if (action == "restore")
            return "Восстановлены данные";

        if (action.compare(
            0, 12, "achievement:"
        ) == 0) {

            return "Достижение: " +
                action.substr(12);
        }

        return "Игровая активность";
    }

    struct State {

        int section = Recent;

        int selected = 0;
        int scroll = 0;

        std::vector<Item> items;

        void updateScroll() {

            if (items.empty()) {

                selected = 0;
                scroll = 0;

                return;
            }

            selected = std::clamp(
                selected,
                0,
                static_cast<int>(
                    items.size()
                ) - 1
            );

            if (selected < scroll)
                scroll = selected;

            if (selected >=
                scroll + VISIBLE_ROWS) {

                scroll =
                    selected - VISIBLE_ROWS + 1;
            }

            scroll = std::clamp(
                scroll,
                0,
                std::max(
                    0,
                    static_cast<int>(
                        items.size()
                    ) - VISIBLE_ROWS
                )
            );
        }

        void move(int delta) {

            selected += delta;

            updateScroll();
        }

        void rebuild(
            const PlayerData::Store& player,
            const Lib::Store& library,
            const Catalog::Database& database
        ) {

            items.clear();

            if (section == Recent) {

                for (int id :
                     player.recentGames(100)) {

                    const auto* game =
                        database.findById(id);

                    if (!game)
                        continue;

                    auto info = player.get(id);

                    items.push_back({

                        id,
                        game->name,

                        "Просмотров: " +
                            std::to_string(
                                info.views
                            ),

                        info.lastViewed
                    });
                }

            } else if (section == Completed) {

                for (const auto& game :
                     database.all()) {

                    auto entry =
                        library.get(game.id);

                    auto info =
                        player.get(game.id);

                    if (entry.status != 3 &&
                        info.completedAt <= 0)
                        continue;

                    std::string description =
                        "Игра пройдена";

                    if (entry.rating > 0) {

                        description +=
                            " | Оценка: " +
                            std::to_string(
                                entry.rating
                            ) + "/10";
                    }

                    items.push_back({

                        game.id,
                        game.name,
                        description,
                        info.completedAt
                    });
                }

            } else {

                for (auto it =
                         player.activity.rbegin();

                     it !=
                         player.activity.rend();

                     ++it) {

                    const auto* game =
                        database.findById(
                            it->gameId
                        );

                    items.push_back({

                        it->gameId,

                        actionName(it->action),

                        game
                            ? game->name
                            : "PS4 Library",

                        it->timestamp
                    });
                }
            }

            if (section != Activity) {

                std::stable_sort(
                    items.begin(),
                    items.end(),

                    [](const Item& a,
                       const Item& b) {

                        if (a.timestamp !=
                            b.timestamp) {

                            return a.timestamp >
                                   b.timestamp;
                        }

                        return a.gameId <
                               b.gameId;
                    }
                );
            }

            updateScroll();
        }

        void changeSection(
            int direction,
            const PlayerData::Store& player,
            const Lib::Store& library,
            const Catalog::Database& database
        ) {

            int step =
                direction < 0 ? -1 : 1;

            section =
                (section + step + SectionCount)
                % SectionCount;

            selected = 0;
            scroll = 0;

            rebuild(
                player,
                library,
                database
            );
        }

        int currentGameId() const {

            if (selected < 0 ||
                selected >= static_cast<int>(
                    items.size()
                ))
                return 0;

            return items[selected].gameId;
        }
    };

    inline void drawItem(
        Scene2D& scene,
        Renderer::Rectangle r,
        const Item& item,
        const Catalog::Database& database,
        bool focused,
        const Design::Theme& theme
    ) {

        if (focused) {

            rectangle(
                scene,
                Design::expand(r, 3),
                theme.highlight
            );
        }

        rectangle(scene, r, theme.card);

        Renderer::Rectangle icon = {

            r.x + 12,
            r.y + 10,
            64,
            96
        };

        const auto* game =
            database.findById(
                item.gameId
            );

        if (game) {

            HomeV1::drawCover(
                scene,
                icon,
                game,
                false,
                theme,
                1.0f
            );

        } else {

            rectangle(
                scene,
                icon,
                theme.sidebar
            );

            regularFont.drawCentered(
                scene,
                "*",
                icon.x,
                icon.y + 60,
                icon.width,
                theme.highlight,
                theme.sidebar
            );
        }

        int tx = r.x + 100;

        int tw = r.width - 440;

        regularFont.draw(
            scene,
            item.title.c_str(),
            tx,
            r.y + 43,
            theme.text,
            theme.card,
            tw
        );

        smallFont.draw(
            scene,
            item.description.c_str(),
            tx,
            r.y + 85,
            theme.secondary,
            theme.card,
            tw
        );

        std::string date =
            formatDate(item.timestamp);

        smallFont.draw(
            scene,
            date.c_str(),
            r.x + r.width - 320,
            r.y + 43,
            theme.muted,
            theme.card,
            300
        );
    }

    inline void draw(
        Scene2D& scene,
        const State& state,
        const Catalog::Database& database,
        const Navigation::Layout& layout,
        const Design::State& design
    ) {

        const auto& theme =
            design.colors();

        int x = layout.contentX();
        int w = layout.contentWidth();

        titleFont.draw(
            scene,
            "История",
            x, 85,
            theme.text,
            theme.background,
            w
        );

        const char* sections[] = {

            "Просмотры",
            "Прохождения",
            "Активность"
        };

        int buttonWidth =
            (w - 40) / 3;

        for (int i = 0;
             i < SectionCount;
             i++) {

            HomeV1::drawButton(
                scene,
                {
                    x + i *
                        (buttonWidth + 20),

                    120,
                    buttonWidth,
                    60
                },
                sections[i],
                state.section == i,
                theme
            );
        }

        std::string summary =
            "Записей: " +
            std::to_string(
                state.items.size()
            );

        smallFont.draw(
            scene,
            summary.c_str(),
            x, 220,
            theme.secondary,
            theme.background,
            w
        );

        if (state.items.empty()) {

            regularFont.drawCentered(
                scene,
                "История пока пуста",
                x, 500, w,
                theme.text,
                theme.background
            );

            smallFont.drawCentered(
                scene,
                "Здесь появится твоя активность",
                x, 555, w,
                theme.muted,
                theme.background
            );

        } else {

            for (int i = 0;
                 i < VISIBLE_ROWS;
                 i++) {

                int index =
                    state.scroll + i;

                if (index >= static_cast<int>(
                    state.items.size()
                ))
                    break;

                drawItem(
                    scene,
                    {
                        x,
                        240 + i * 122,
                        w,
                        116
                    },
                    state.items[index],
                    database,
                    index == state.selected,
                    theme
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
            "Square: вкладка | X: открыть | Стрелки: прокрутка",
            layout.sidebarWidth(),
            1050,
            1920 - layout.sidebarWidth(),
            theme.text,
            theme.sidebar
        );
    }
}
