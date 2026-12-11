#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <unistd.h>
#include <sys/stat.h>
#include "json.hpp"

namespace Lib {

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
};

struct Store {
    std::unordered_map<int, Entry> entries;
    std::string path;
    std::string errorMsg;

    bool load(const std::string& p) {
        path = p;
        entries.clear();
        errorMsg.clear();
        FILE* f = std::fopen(p.c_str(), "rb");
        if (!f) {
            return true;
        }
        std::fseek(f, 0, SEEK_END);
        long sz = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (sz <= 0 || sz > 16 * 1024 * 1024) {
            std::fclose(f);
            errorMsg = "library.json size invalid";
            return false;
        }
        std::string buf;
        buf.resize((size_t)sz);
        size_t rd = std::fread(&buf[0], 1, (size_t)sz, f);
        std::fclose(f);
        if (rd != (size_t)sz) {
            errorMsg = "library.json read failed";
            return false;
        }
        try {
            auto j = nlohmann::json::parse(buf);
            if (j.contains("entries") && j["entries"].is_array()) {
                for (auto& e : j["entries"]) {
                    if (!e.contains("id")) continue;
                    int id = e.value("id", -1);
                    if (id < 0) continue;
                    Entry en;
                    en.status = e.value("status", 0);
                    en.favorite = e.value("favorite", false);
                    en.updatedAt = e.value("updatedAt", 0LL);
                    entries[id] = en;
                }
            }
        } catch (const std::exception& ex) {
            errorMsg = std::string("library.json parse: ") + ex.what();
            return false;
        }
        return true;
    }

    Entry get(int id) const {
        auto it = entries.find(id);
        if (it == entries.end()) return Entry{};
        return it->second;
    }

    void setStatus(int id, Status s) {
        auto& e = entries[id];
        e.status = (int)s;
        e.updatedAt = (long long)std::time(nullptr);
    }

    void toggleFavorite(int id) {
        auto& e = entries[id];
        e.favorite = !e.favorite;
        e.updatedAt = (long long)std::time(nullptr);
    }

    int countByStatus(Status s) const {
        int n = 0;
        for (auto& kv : entries) if (kv.second.status == (int)s) n++;
        return n;
    }

    int countFavorites() const {
        int n = 0;
        for (auto& kv : entries) if (kv.second.favorite) n++;
        return n;
    }

    bool save() {
        if (path.empty()) { errorMsg = "no path"; return false; }
        nlohmann::json j;
        j["version"] = 1;
        j["entries"] = nlohmann::json::array();
        for (auto& kv : entries) {
            nlohmann::json e;
            e["id"] = kv.first;
            e["status"] = kv.second.status;
            e["favorite"] = kv.second.favorite;
            e["updatedAt"] = kv.second.updatedAt;
            j["entries"].push_back(e);
        }
        std::string tmp = path + ".tmp";
        std::string data = j.dump(2);

        FILE* f = std::fopen(tmp.c_str(), "wb");
        if (!f) { errorMsg = "open tmp failed"; return false; }
        size_t wr = std::fwrite(data.data(), 1, data.size(), f);
        std::fflush(f);
        fsync(fileno(f));
        std::fclose(f);
        if (wr != data.size()) { errorMsg = "write tmp failed"; return false; }
        if (std::rename(tmp.c_str(), path.c_str()) != 0) {
            errorMsg = "rename failed";
            return false;
        }
        return true;
    }
};

} // namespace Lib
