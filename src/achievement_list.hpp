#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>

#include "recommendations.hpp"

namespace AchievementList {

    enum Rarity {
        Bronze,
        Silver,
        Gold,
        Platinum
    };

    inline void add(
        Recommendations::Statistics& stats,
        const std::string& name,
        const std::string& description,
        int progress,
        int target
    ) {
        stats.achievements.push_back({
            name, description, progress, target
        });
    }

    inline void expand(
        Recommendations::Statistics& stats,
        const Catalog::Database& database,
        const Lib::Store& store
    ) {

        stats.achievements.clear();

        int perfect = 0;
        int terrible = 0;
        int underrated = 0;
        int overrated = 0;
        int horror = 0;
        int detailed = 0;
        int completedFavorites = 0;
        int completedPerfect = 0;
        int completedLow = 0;
        int completedHigh = 0;
        int completedRated = 0;
        int completedNotes = 0;
        int oldGames = 0;
        int modernGames = 0;
        int retroGames = 0;
        int longNotes = 0;
        int favoriteRated = 0;
        int favoriteNotes = 0;
        int ratedHorror = 0;
        int horrorPerfect = 0;

        std::unordered_set<int> years;
        std::unordered_set<int> decades;
        std::unordered_set<int> ratingValues;

        std::unordered_map<std::string, int>
            completedGenres;

        for (const auto& game : database.all()) {

            auto entry = store.get(game.id);

            bool completed = entry.status == 3;

            if (entry.rating == 10)
                perfect++;

            if (entry.rating == 1)
                terrible++;

            if (entry.rating > 0)
                ratingValues.insert(entry.rating);

            if (entry.rating == 10 &&
                game.rating > 0 &&
                game.rating < 3.0f)
                underrated++;

            if (entry.rating == 1 &&
                game.rating >= 4.0f)
                overrated++;

            if (entry.notes.size() >= 160)
                longNotes++;

            if (entry.favorite &&
                entry.rating > 0)
                favoriteRated++;

            if (entry.favorite &&
                !entry.notes.empty())
                favoriteNotes++;

            if (game.isHorror &&
                entry.rating > 0)
                ratedHorror++;

            if (game.isHorror &&
                entry.rating == 10)
                horrorPerfect++;

            if (!completed)
                continue;

            if (game.isHorror)
                horror++;

            if (entry.favorite)
                completedFavorites++;

            if (entry.rating == 10)
                completedPerfect++;

            if (entry.rating > 0)
                completedRated++;

            if (!entry.notes.empty())
                completedNotes++;

            if (entry.rating > 0 &&
                !entry.notes.empty())
                detailed++;

            if (game.rating > 0 &&
                game.rating < 3.0f)
                completedLow++;

            if (game.rating >= 4.0f)
                completedHigh++;

            if (game.year > 0) {

                years.insert(game.year);
                decades.insert(game.year / 10);

                if (game.year < 2010)
                    oldGames++;

                if (game.year >= 2020)
                    modernGames++;

                if (game.year < 2000)
                    retroGames++;
            }

            std::unordered_set<std::string> seen;

            for (const auto& genre : game.genres) {

                auto key = Catalog::normalize(genre);

                if (!key.empty() &&
                    seen.insert(key).second) {

                    completedGenres[key]++;
                }
            }
        }

        // 1-15: Completion.

        add(stats, "Первый финал",
            "Пройти первую игру",
            stats.completed, 1);

        add(stats, "Трилогия",
            "Пройти 3 игры",
            stats.completed, 3);

        add(stats, "Пять историй",
            "Пройти 5 игр",
            stats.completed, 5);

        add(stats, "Опытный игрок",
            "Пройти 10 игр",
            stats.completed, 10);

        add(stats, "Игровой марафон",
            "Пройти 25 игр",
            stats.completed, 25);

        add(stats, "Ветеран",
            "Пройти 50 игр",
            stats.completed, 50);

        add(stats, "Легенда PlayStation",
            "Пройти 100 игр",
            stats.completed, 100);

        add(stats, "Любимая история",
            "Пройти 5 избранных игр",
            completedFavorites, 5);

        add(stats, "Безупречный вкус",
            "Пройти 10 игр с оценкой 10/10",
            completedPerfect, 10);

        add(stats, "Против течения",
            "Пройти 5 игр с RAWG ниже 3",
            completedLow, 5);

        add(stats, "Проверенная классика",
            "Пройти 10 игр с RAWG от 4",
            completedHigh, 10);

        add(stats, "Последнее слово",
            "Оценить 5 пройденных игр",
            completedRated, 5);

        add(stats, "После титров",
            "Оставить заметки о 5 пройденных играх",
            completedNotes, 5);

        add(stats, "Ничего не забыто",
            "Пройти, оценить и описать игру",
            detailed, 1);

        add(stats, "Игровой летописец",
            "Пройти, оценить и описать 10 игр",
            detailed, 10);

        // 16-35: Genres.

        struct GenreRule {
            const char* genre;
            const char* first;
            const char* master;
        };

        const GenreRule rules[] = {

            {"Action",
             "В центре событий",
             "Мастер экшена"},

            {"Adventure",
             "Искатель приключений",
             "Великий путешественник"},

            {"RPG",
             "Начало легенды",
             "Герой ролевых миров"},

            {"Shooter",
             "Меткий стрелок",
             "Мастер стрельбы"},

            {"Platformer",
             "Первый прыжок",
             "Мастер платформеров"},

            {"Racing",
             "На старте",
             "Король скорости"},

            {"Puzzle",
             "Первая загадка",
             "Великий мыслитель"},

            {"Strategy",
             "Тактик",
             "Великий стратег"},

            {"Fighting",
             "Первый поединок",
             "Чемпион арены"},

            {"Sports",
             "Начинающий спортсмен",
             "Спортивная легенда"}
        };

        for (const auto& rule : rules) {

            int count = completedGenres[
                Catalog::normalize(rule.genre)
            ];

            add(stats, rule.first,
                std::string("Пройти игру жанра ") +
                rule.genre, count, 1);

            add(stats, rule.master,
                std::string("Пройти 10 игр жанра ") +
                rule.genre, count, 10);
        }

        // 36-45: Horror.

        add(stats, "Не боюсь темноты",
            "Пройти первый хоррор",
            horror, 1);

        add(stats, "Ночной кошмар",
            "Пройти 3 хоррора",
            horror, 3);

        add(stats, "Охотник за кошмарами",
            "Пройти 5 хорроров",
            horror, 5);

        add(stats, "Повелитель кошмаров",
            "Пройти 10 хорроров",
            horror, 10);

        add(stats, "За гранью страха",
            "Пройти 25 хорроров",
            horror, 25);

        add(stats, "Ужасный критик",
            "Оценить первый хоррор",
            ratedHorror, 1);

        add(stats, "Знаток страха",
            "Оценить 10 хорроров",
            ratedHorror, 10);

        add(stats, "Прекрасный кошмар",
            "Оценить хоррор на 10/10",
            horrorPerfect, 1);

        add(stats, "Любовь к ужасам",
            "Оценить 5 хорроров на 10/10",
            horrorPerfect, 5);

        add(stats, "Последний выживший",
            "Пройти 50 хорроров",
            horror, 50);

        // 46-55: Gaming history.

        add(stats, "Старая школа",
            "Пройти игру до 2010 года",
            oldGames, 1);

        add(stats, "Ностальгия",
            "Пройти 5 игр до 2010 года",
            oldGames, 5);

        add(stats, "Хранитель прошлого",
            "Пройти 10 игр до 2010 года",
            oldGames, 10);

        add(stats, "Новое поколение",
            "Пройти игру от 2020 года",
            modernGames, 1);

        add(stats, "Современный игрок",
            "Пройти 10 игр от 2020 года",
            modernGames, 10);

        add(stats, "Ретро",
            "Пройти игру до 2000 года",
            retroGames, 1);

        add(stats, "Машина времени",
            "Пройти игры трёх десятилетий",
            static_cast<int>(decades.size()), 3);

        add(stats, "Историк",
            "Пройти игры четырёх десятилетий",
            static_cast<int>(decades.size()), 4);

        add(stats, "Сквозь годы",
            "Пройти игры пяти разных лет",
            static_cast<int>(years.size()), 5);

        add(stats, "Хроника поколений",
            "Пройти игры десяти разных лет",
            static_cast<int>(years.size()), 10);

        // 56-75: Personal opinions.

        add(stats, "Первое мнение",
            "Оценить игру",
            stats.rated, 1);

        add(stats, "Начинающий критик",
            "Оценить 5 игр",
            stats.rated, 5);

        add(stats, "Критик",
            "Оценить 10 игр",
            stats.rated, 10);

        add(stats, "Игровой эксперт",
            "Оценить 25 игр",
            stats.rated, 25);

        add(stats, "Главный критик",
            "Оценить 50 игр",
            stats.rated, 50);

        add(stats, "Идеальная игра",
            "Поставить оценку 10/10",
            perfect, 1);

        add(stats, "Три шедевра",
            "Оценить 3 игры на 10/10",
            perfect, 3);

        add(stats, "Десятка из десяти",
            "Оценить 10 игр на 10/10",
            perfect, 10);

        add(stats, "Полное разочарование",
            "Поставить оценку 1/10",
            terrible, 1);

        add(stats, "Строгий судья",
            "Оценить 5 игр на 1/10",
            terrible, 5);

        add(stats, "Непонятый шедевр",
            "Поставить 10 игре с RAWG ниже 3",
            underrated, 1);

        add(stats, "Скрытые сокровища",
            "Найти 3 низкорейтинговых шедевра",
            underrated, 3);

        add(stats, "Вопреки критикам",
            "Поставить 1 игре с RAWG от 4",
            overrated, 1);

        add(stats, "Непопулярное мнение",
            "Поставить 1 трём играм с RAWG от 4",
            overrated, 3);

        add(stats, "Разные впечатления",
            "Использовать 3 разных оценки",
            static_cast<int>(ratingValues.size()), 3);

        add(stats, "Шкала эмоций",
            "Использовать 5 разных оценок",
            static_cast<int>(ratingValues.size()), 5);

        add(stats, "Полный спектр",
            "Использовать все оценки от 1 до 10",
            static_cast<int>(ratingValues.size()), 10);

        add(stats, "Верность вкусу",
            "Оценить 5 избранных игр",
            favoriteRated, 5);

        add(stats, "Личный топ",
            "Оценить 10 избранных игр",
            favoriteRated, 10);

        add(stats, "Серьёзный подход",
            "Оценить 20 пройденных игр",
            completedRated, 20);

        // 76-85: Notes.

        add(stats, "Первая запись",
            "Написать заметку",
            stats.notes, 1);

        add(stats, "Личный дневник",
            "Написать 5 заметок",
            stats.notes, 5);

        add(stats, "Игровые воспоминания",
            "Написать 10 заметок",
            stats.notes, 10);

        add(stats, "Личный журнал",
            "Написать 20 заметок",
            stats.notes, 20);

        add(stats, "Автор энциклопедии",
            "Написать 50 заметок",
            stats.notes, 50);

        add(stats, "Есть что рассказать",
            "Написать заметку от 160 байт",
            longNotes, 1);

        add(stats, "Мастер слова",
            "Написать 5 длинных заметок",
            longNotes, 5);

        add(stats, "Дорогие воспоминания",
            "Описать 3 избранные игры",
            favoriteNotes, 3);

        add(stats, "Истории для души",
            "Описать 10 избранных игр",
            favoriteNotes, 10);

        add(stats, "После финала",
            "Описать 20 пройденных игр",
            completedNotes, 20);

        // 86-95: Variety and favorites.

        int genres = static_cast<int>(
            completedGenres.size()
        );

        add(stats, "Без предрассудков",
            "Пройти игры трёх жанров",
            genres, 3);

        add(stats, "Разносторонний игрок",
            "Пройти игры пяти жанров",
            genres, 5);

        add(stats, "Всеядный",
            "Пройти игры десяти жанров",
            genres, 10);

        add(stats, "Любовь с первого взгляда",
            "Найти первую любимую игру",
            stats.favorites, 1);

        add(stats, "Моя пятёрка",
            "Найти 5 любимых игр",
            stats.favorites, 5);

        add(stats, "Любимые игры",
            "Найти 10 любимых игр",
            stats.favorites, 10);

        add(stats, "Близкие сердцу",
            "Пройти 10 избранных игр",
            completedFavorites, 10);

        add(stats, "Игры для души",
            "Пройти 25 избранных игр",
            completedFavorites, 25);

        add(stats, "Золотой стандарт",
            "Пройти 20 игр с оценкой 10/10",
            completedPerfect, 20);

        add(stats, "Моя энциклопедия",
            "Пройти, оценить и описать 25 игр",
            detailed, 25);

        // 96-99: Secret achievements.

        add(stats, "Не такой как все",
            "Пройти 10 игр с RAWG ниже 3",
            completedLow, 10);

        add(stats, "Другая эпоха",
            "Пройти 3 игры до 2000 года",
            retroGames, 3);

        add(stats, "Золотое десятилетие",
            "Пройти игры двадцати разных лет",
            static_cast<int>(years.size()), 20);

        add(stats, "За пределами жанров",
            "Пройти игры пятнадцати жанров",
            genres, 15);

        // 100: Platinum.

        add(stats, "Абсолютный коллекционер",
            "Получить остальные 99 достижений",
            0, 99);
    }

    inline Rarity rarity(
        const Recommendations::Achievement& a
    ) {

        if (a.name == "Абсолютный коллекционер")
            return Platinum;

        if (a.target >= 25)
            return Gold;

        if (a.target >= 5)
            return Silver;

        return Bronze;
    }

    inline const char* rarityName(Rarity rarity) {

        switch (rarity) {

            case Platinum:
                return Locale::get(Locale::Key::Platinum);

            case Gold:
                return Locale::get(Locale::Key::Gold);

            case Silver:
                return Locale::get(Locale::Key::Silver);

            default:
                return Locale::get(Locale::Key::Bronze);
        }
    }

    inline bool secret(
        const Recommendations::Achievement& a
    ) {

        return
            a.name == "Не такой как все" ||
            a.name == "Другая эпоха" ||
            a.name == "Золотое десятилетие" ||
            a.name == "За пределами жанров" ||
            a.name == "Непонятый шедевр" ||
            a.name == "Вопреки критикам" ||
            a.name == "Полное разочарование" ||
            a.name == "Прекрасный кошмар" ||
            a.name == "Полный спектр";
    }
}
