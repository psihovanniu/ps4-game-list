#include <cassert>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <unordered_set>

#include "catalog.hpp"
#include "library.hpp"
#include "player_data.hpp"
#include "recommendations_v1.hpp"

int main() {

    namespace fs = std::filesystem;

    fs::create_directories("test_recommendations_data");

    Catalog::Json games = Catalog::Json::array();

    for (int id = 1; id <= 100; id++) {

        bool horror = id % 2 == 0;

        games.push_back({
            {"id", id},
            {"name", "Test Game " + std::to_string(id)},
            {"year", "2020"},
            {"rating", 4.0},
            {"is_horror", horror},
            {"genres", Catalog::Json::array({
                horror ? "Хорроры" : "Спорт"
            })},
            {"tags", Catalog::Json::array({
                horror ? "horror" : "football"
            })}
        });
    }

    {
        std::ofstream file(
            "test_recommendations_data/games.json"
        );

        file << games.dump(2);
    }

    Catalog::Database database;

    assert(database.load(
        "test_recommendations_data/games.json"
    ));

    assert(database.count() == 100);

    std::cout << "PASS: Catalog loading\n";

    database.filter("", "", true);

    assert(database.visibleCount() == 50);

    std::cout << "PASS: Horror filter\n";

    database.filter("", "СПОРТ", false);

    assert(database.visibleCount() == 50);

    std::cout << "PASS: Genre filter\n";

    database.filter("TEST GAME 100");

    assert(database.visibleCount() == 1);

    assert(database.get(0)->id == 100);

    std::cout << "PASS: Search\n";

    database.resetFilter();

    Lib::Store library;

    assert(library.load(
        "test_recommendations_data/library.json"
    ));

    PlayerData::Store player;

    assert(player.load(
        "test_recommendations_data/player.json"
    ));

    RecommendationsV1::Engine engine;

    assert(engine.randomGame() == nullptr);

    std::cout << "PASS: Empty recommendations\n";

    engine.rebuild(
        database,
        library,
        player
    );

    assert(engine.count() == 100);

    auto recommended = engine.recommend(8);

    assert(recommended.size() == 8);

    std::unordered_set<int> unique;

    for (const auto* game : recommended) {

        assert(game != nullptr);

        assert(unique.insert(
            game->id
        ).second);
    }

    std::cout << "PASS: Unique recommendations\n";

    unique.clear();

    for (int i = 0; i < 21; i++) {

        const auto* game =
            engine.randomGame();

        assert(game != nullptr);

        assert(unique.insert(
            game->id
        ).second);
    }

    std::cout << "PASS: Random history\n";

    engine.clear();

    engine.rebuild(
        database,
        library,
        player
    );

    for (int i = 0; i < 100; i++) {

        const auto* game =
            engine.randomGame(true);

        assert(game != nullptr);

        assert(game->isHorror);
    }

    std::cout << "PASS: Random horror\n";

    library.setStatus(
        1,
        Lib::Status::Completed
    );

    library.setRating(2, 1);

    engine.rebuild(
        database,
        library,
        player
    );

    assert(engine.count() == 98);

    for (const auto* game :
         engine.recommend(100)) {

        assert(game->id != 1);
        assert(game->id != 2);
    }

    std::cout << "PASS: Excluded games\n";

    for (int id = 1; id <= 100; id++) {

        library.setStatus(
            id,
            Lib::Status::Completed
        );
    }

    engine.rebuild(
        database,
        library,
        player
    );

    assert(engine.count() == 0);

    assert(engine.randomGame() == nullptr);

    assert(engine.randomGame(true) == nullptr);

    assert(engine.featured() == nullptr);

    std::cout << "PASS: No eligible games\n";

    fs::remove_all(
        "test_recommendations_data"
    );

    std::cout <<
        "\nALL RECOMMENDATION TESTS PASSED\n";

    return 0;
}
