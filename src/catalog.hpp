#pragma once

#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>

#include "json.hpp"

namespace Catalog {

    using Json = nlohmann::json;

    struct Game {

        int id = 0;
        int year = 0;

        float rating = 0.0f;

        bool isHorror = false;

        std::string name;
        std::string description;
        std::string descriptionLanguage;

        std::string cover;
        std::string image;

        std::vector<std::string> genres;
        std::vector<std::string> tags;

        std::string searchName;
    };

    inline std::string normalize(
        const std::string& text
    ) {

        std::string result;

        for (size_t i = 0; i < text.size(); i++) {

            unsigned char c = text[i];

            if (c >= 'A' && c <= 'Z') {

                result += char(c + 32);

            } else if (
                c == 0xD0 &&
                i + 1 < text.size()
            ) {

                unsigned char b = text[i + 1];

                if (b >= 0x90 && b <= 0x9F) {

                    result += char(0xD0);
                    result += char(b + 32);
                    i++;

                } else if (
                    b >= 0xA0 && b <= 0xAF
                ) {

                    result += char(0xD1);
                    result += char(b - 32);
                    i++;

                } else if (b == 0x81) {

                    result += char(0xD1);
                    result += char(0x91);
                    i++;

                } else {

                    result += char(c);
                }

            } else {

                result += char(c);
            }
        }

        return result;
    }

    inline std::string readString(
        const Json& object,
        const char* key
    ) {

        auto it = object.find(key);

        if (it != object.end() &&
            it->is_string()) {

            return it->get<std::string>();
        }

        return "";
    }

    inline int readInt(
        const Json& object,
        const char* key
    ) {

        auto it = object.find(key);

        if (it == object.end())
            return 0;

        if (it->is_number_integer())
            return it->get<int>();

        if (it->is_string()) {

            int value = 0;

            sscanf(
                it->get<std::string>().c_str(),
                "%d",
                &value
            );

            return value;
        }

        return 0;
    }

    inline std::vector<std::string> readList(
        const Json& object,
        const char* key
    ) {

        std::vector<std::string> result;

        auto it = object.find(key);

        if (it == object.end() ||
            !it->is_array())
            return result;

        for (const auto& item : *it) {

            if (item.is_string()) {

                result.push_back(
                    item.get<std::string>()
                );

            } else if (item.is_object()) {

                std::string name =
                    readString(item, "name");

                if (!name.empty())
                    result.push_back(name);
            }
        }

        return result;
    }

    class Database {

    private:

        std::vector<Game> games;

        std::vector<size_t> visible;

        std::string errorMessage;

    public:

        bool load(const char* path) {

            errorMessage.clear();

            FILE* file = fopen(path, "rb");

            if (!file) {

                errorMessage =
                    "Cannot open catalog";

                return false;
            }

            fseek(file, 0, SEEK_END);

            long size = ftell(file);

            rewind(file);

            if (
                size <= 0 ||
                size > 64 * 1024 * 1024
            ) {

                fclose(file);

                errorMessage =
                    "Invalid catalog size";

                return false;
            }

            std::string buffer(
                static_cast<size_t>(size),
                '\0'
            );

            size_t bytes = fread(
                &buffer[0],
                1,
                buffer.size(),
                file
            );

            fclose(file);

            if (bytes != buffer.size()) {

                errorMessage =
                    "Catalog read failed";

                return false;
            }

            Json root = Json::parse(
                buffer,
                nullptr,
                false
            );

            if (root.is_discarded()) {

                errorMessage =
                    "Invalid JSON";

                return false;
            }

            const Json* items = &root;

            if (root.is_object()) {

                auto it = root.find("games");

                if (it != root.end())
                    items = &(*it);
            }

            if (!items->is_array()) {

                errorMessage =
                    "Invalid catalog format";

                return false;
            }

            std::vector<Game> loaded;

            loaded.reserve(items->size());

            for (const auto& item : *items) {

                if (!item.is_object())
                    continue;

                Game game;

                game.id = readInt(item, "id");

                game.year = readInt(
                    item, "year"
                );

                game.name = readString(
                    item, "name"
                );

                if (
                    game.id <= 0 ||
                    game.name.empty()
                )
                    continue;

                game.description = readString(
                    item, "description"
                );

                if (game.description.empty()) {

                    game.description =
                        readString(
                            item,
                            "description_original"
                        );
                }

                game.descriptionLanguage =
                    readString(
                        item,
                        "description_language"
                    );

                game.genres = readList(
                    item, "genres"
                );

                game.tags = readList(
                    item, "tags"
                );

                auto rating =
                    item.find("rating");

                if (rating != item.end() &&
                    rating->is_number()) {

                    game.rating =
                        rating->get<float>();
                }

                auto horror =
                    item.find("is_horror");

                if (horror != item.end() &&
                    horror->is_boolean()) {

                    game.isHorror =
                        horror->get<bool>();
                }

                game.cover =
                    "covers/" +
                    std::to_string(game.id) +
                    ".jpg";

                game.image = readString(
                    item, "image"
                );

                if (game.image.empty()) {

                    game.image =
                        "images/" +
                        std::to_string(game.id) +
                        ".jpg";
                }

                game.searchName =
                    normalize(game.name);

                loaded.push_back(
                    std::move(game)
                );
            }

            if (loaded.empty()) {

                errorMessage =
                    "Catalog is empty";

                return false;
            }

            games.swap(loaded);

            resetFilter();

            return true;
        }

        void resetFilter() {

            visible.clear();

            visible.reserve(games.size());

            for (
                size_t i = 0;
                i < games.size();
                i++
            ) {

                visible.push_back(i);
            }
        }

        void filter(
            const std::string& query = "",
            const std::string& genre = "",
            bool horrorOnly = false
        ) {

            visible.clear();

            std::string search =
                normalize(query);

            std::string wantedGenre =
                normalize(genre);

            for (
                size_t i = 0;
                i < games.size();
                i++
            ) {

                const Game& game = games[i];

                if (
                    horrorOnly &&
                    !game.isHorror
                )
                    continue;

                if (
                    !search.empty() &&
                    game.searchName.find(search)
                    == std::string::npos
                )
                    continue;

                if (!wantedGenre.empty()) {

                    bool found = false;

                    for (
                        const auto& g :
                        game.genres
                    ) {

                        if (
                            normalize(g)
                            == wantedGenre
                        ) {

                            found = true;
                            break;
                        }
                    }

                    if (!found)
                        continue;
                }

                visible.push_back(i);
            }
        }

        const Game* get(size_t index) const {

            if (index >= visible.size())
                return nullptr;

            return &games[visible[index]];
        }

        const Game* findById(int id) const {

            for (const auto& game : games) {

                if (game.id == id)
                    return &game;
            }

            return nullptr;
        }

        size_t count() const {
            return games.size();
        }

        size_t visibleCount() const {
            return visible.size();
        }

        const std::string& error() const {
            return errorMessage;
        }

        const std::vector<Game>& all() const {
            return games;
        }
    };
}
