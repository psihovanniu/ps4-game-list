#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <cerrno>
#include <unistd.h>
#include "json.hpp"

namespace Lib {

using Json = nlohmann::json;

enum class Status : int {
    None = 0,
    Planned = 1,
    Playing = 2,
    Completed = 3,
    Dropped = 4
};

struct Entry {
    int status = 0;
    bool favorite = false;
    long long updatedAt = 0;
    int rating = 0;
    std::string notes;
};

struct Profile {
    std::string name = Locale::get(Locale::Key::Player);
    int avatar = 0;
};

struct Settings {
    bool autoBackup = true;
    bool performanceMode = false;
    bool showFPS = false;
    bool animations = true;
    int theme = 0;
    int language = 0;
    int catalogSort = 0;
    int librarySort = 0;
};

struct Store {

    std::unordered_map<int, Entry> entries;

    Profile profile;
    Settings settings;

    std::string path;
    std::string errorMsg;

    bool writable = true;

    static bool missing(
        const std::string& filename
    ) {

        errno = 0;

        return access(
            filename.c_str(), F_OK
        ) != 0 && errno == ENOENT;
    }

    static bool readFile(
        const std::string& filename,
        std::string& data
    ) {
        FILE* f = std::fopen(filename.c_str(), "rb");

        if (!f)
            return false;

        if (std::fseek(f, 0, SEEK_END) != 0) {
            std::fclose(f);
            return false;
        }

        long size = std::ftell(f);
        std::rewind(f);

        if (size <= 0 || size > 16 * 1024 * 1024) {
            std::fclose(f);
            return false;
        }

        data.resize(static_cast<size_t>(size));

        size_t count = std::fread(
            &data[0], 1, data.size(), f
        );

        std::fclose(f);

        return count == data.size();
    }

    static bool writeAtomic(
        const std::string& filename,
        const std::string& data
    ) {
        std::string temp = filename + ".tmp";

        FILE* f = std::fopen(temp.c_str(), "wb");

        if (!f)
            return false;

        bool ok = std::fwrite(
            data.data(), 1, data.size(), f
        ) == data.size();

        if (std::fflush(f) != 0)
            ok = false;

        if (fsync(fileno(f)) != 0)
            ok = false;

        if (std::fclose(f) != 0)
            ok = false;

        if (!ok) {
            std::remove(temp.c_str());
            return false;
        }

        if (std::rename(
            temp.c_str(), filename.c_str()
        ) != 0) {
            std::remove(temp.c_str());
            return false;
        }

        return true;
    }

    bool decode(const std::string& data) {

        try {
            Json j = Json::parse(data);

            if (!j.is_object() ||
                !j.contains("entries") ||
                !j["entries"].is_array()) {
                return false;
            }

            std::unordered_map<int, Entry> loaded;

            Profile newProfile;
            Settings newSettings;

            for (const auto& item : j["entries"]) {

                int id = item.value("id", -1);

                if (id <= 0)
                    continue;

                Entry e;

                e.status = std::clamp(
                    item.value("status", 0), 0, 4
                );

                e.favorite = item.value(
                    "favorite", false
                );

                e.updatedAt = item.value(
                    "updatedAt", 0LL
                );

                e.rating = std::clamp(
                    item.value("rating", 0), 0, 10
                );

                e.notes = item.value(
                    "notes", std::string()
                );

                loaded[id] = e;
            }

            if (j.contains("profile") &&
                j["profile"].is_object()) {

                const auto& p = j["profile"];

                newProfile.name = p.value(
                    "name", std::string(Locale::get(Locale::Key::Player))
                );

                newProfile.avatar = std::clamp(
                    p.value("avatar", 0), 0, 7
                );
            }

            if (j.contains("settings") &&
                j["settings"].is_object()) {

                const auto& s = j["settings"];

                newSettings.autoBackup =
                    s.value("autoBackup", true);

                newSettings.performanceMode =
                    s.value("performanceMode", false);

                newSettings.showFPS =
                    s.value("showFPS", false);

                newSettings.animations =
                    s.value("animations", true);

                if (s.contains("language") && s["language"].is_number_integer()) {
                    auto lang = s["language"].get<long long>();
                    if (lang >= 0 && lang < 6) newSettings.language = int(lang);
                }
                newSettings.theme = std::clamp(
                    s.value("theme", 0), 0, 5
                );

                newSettings.catalogSort = std::clamp(
                    s.value("catalogSort", 0), 0, 7
                );

                newSettings.librarySort = std::clamp(
                    s.value("librarySort", 0), 0, 4
                );
            }

            entries.swap(loaded);
            profile = newProfile;
            settings = newSettings;

            return true;

        } catch (...) {
            return false;
        }
    }

    std::string encode() const {

        Json j;

        j["version"] = 2;
        j["entries"] = Json::array();

        for (const auto& kv : entries) {

            const Entry& e = kv.second;

            j["entries"].push_back({
                {"id", kv.first},
                {"status", e.status},
                {"favorite", e.favorite},
                {"updatedAt", e.updatedAt},
                {"rating", e.rating},
                {"notes", e.notes}
            });
        }

        j["profile"] = {
            {"name", profile.name},
            {"avatar", profile.avatar}
        };

        j["settings"] = {
            {"autoBackup", settings.autoBackup},
            {"performanceMode", settings.performanceMode},
            {"showFPS", settings.showFPS},
            {"animations", settings.animations},
            {"theme", settings.theme},
            {"language", settings.language},
            {"catalogSort", settings.catalogSort},
            {"librarySort", settings.librarySort}
        };

        return j.dump(2);
    }

    bool load(const std::string& filename) {

        path = filename;
        errorMsg.clear();
        writable = false;

        std::string data;

        if (readFile(path, data) && decode(data)) {
            writable = true;
            return true;
        }

        if (readFile(path + ".bak", data) &&
            decode(data)) {

            if (!writeAtomic(path, data)) {

                errorMsg =
                    "Cannot restore library from backup";

                return false;
            }

            writable = true;
            errorMsg = "Recovered from backup";
            return true;
        }

        if (missing(path) &&
            missing(path + ".bak")) {

            entries.clear();
            profile = Profile{};
            settings = Settings{};

            writable = true;
            return true;
        }

        errorMsg = "Cannot read library or backup";
        return false;
    }

    Entry get(int id) const {

        auto it = entries.find(id);

        if (it == entries.end())
            return Entry{};

        return it->second;
    }

    void touch(int id) {
        entries[id].updatedAt =
            static_cast<long long>(std::time(nullptr));
    }

    void setStatus(int id, Status status) {
        entries[id].status = static_cast<int>(status);
        touch(id);
    }

    void toggleFavorite(int id) {
        entries[id].favorite = !entries[id].favorite;
        touch(id);
    }

    void setRating(int id, int rating) {
        entries[id].rating = std::clamp(rating, 0, 10);
        touch(id);
    }

    void setNotes(int id, const std::string& notes) {
        entries[id].notes = notes;
        touch(id);
    }

    bool hasData(int id) const {

        Entry e = get(id);

        return e.status != 0 ||
               e.favorite ||
               e.rating > 0 ||
               !e.notes.empty();
    }

    void removeEmpty(int id) {
        if (!hasData(id))
            entries.erase(id);
    }

    int countByStatus(Status status) const {

        int count = 0;

        for (const auto& kv : entries) {
            if (kv.second.status ==
                static_cast<int>(status))
                count++;
        }

        return count;
    }

    int countFavorites() const {

        int count = 0;

        for (const auto& kv : entries) {
            if (kv.second.favorite)
                count++;
        }

        return count;
    }

    int countRated() const {

        int count = 0;

        for (const auto& kv : entries) {
            if (kv.second.rating > 0)
                count++;
        }

        return count;
    }

    float averageRating() const {

        int sum = 0;
        int count = 0;

        for (const auto& kv : entries) {

            if (kv.second.rating > 0) {
                sum += kv.second.rating;
                count++;
            }
        }

        return count > 0
            ? static_cast<float>(sum) / count
            : 0.0f;
    }

    bool backup() {

        if (!writable || path.empty())
            return false;

        return writeAtomic(path + ".bak", encode());
    }

    bool save() {

        if (!writable || path.empty())
            return false;

        return writeAtomic(path, encode());
    }
};

}
