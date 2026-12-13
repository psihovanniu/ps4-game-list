
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>
#include <memory>
#include <list>
#include <unordered_map>
#include <chrono>

#include "stb_image.h"
#include "graphics.h"
#include "renderer.hpp"

namespace Images {

    constexpr size_t CACHE_LIMIT = 64;

    struct Image {

        std::string path;

        int width = 0;
        int height = 0;

        uint64_t lastUsed = 0;

        std::vector<uint8_t> pixels;
    };

    class Cache {

    private:

        using Clock =
            std::chrono::steady_clock;

        using ImageList =
            std::list<Image>;

        ImageList entries;

        std::unordered_map<
            std::string,
            ImageList::iterator
        > index;

        std::unordered_map<
            std::string,
            Clock::time_point
        > failed;

        uint64_t counter = 0;

        size_t usedMemory = 0;

        size_t maxEntries = CACHE_LIMIT;

        size_t maxMemory =
            48 * 1024 * 1024;

        std::vector<size_t> offsets;

        void evictOldest() {

            if (entries.empty())
                return;

            auto& image = entries.back();

            usedMemory -=
                image.pixels.capacity();

            index.erase(image.path);

            entries.pop_back();
        }

        void trim(size_t incoming = 0) {

            while (!entries.empty() &&

                (
                    entries.size() >= maxEntries ||

                    usedMemory + incoming >
                        maxMemory
                )
            ) {

                evictOldest();
            }
        }

        void markFailed(
            const std::string& path
        ) {

            if (failed.size() >= 512)
                failed.clear();

            failed[path] = Clock::now();
        }

    public:

        Cache() {

            index.reserve(CACHE_LIMIT);

            offsets.reserve(1920);
        }

        Cache(const Cache&) = delete;

        Cache& operator=(const Cache&) = delete;

        void setPerformanceMode(bool enabled) {

            maxEntries = enabled ? 24 : 64;

            maxMemory = enabled

                ? 16 * 1024 * 1024

                : 48 * 1024 * 1024;

            while (!entries.empty() &&

                (
                    entries.size() > maxEntries ||

                    usedMemory > maxMemory
                )
            ) {

                evictOldest();
            }
        }

        const Image* get(
            const std::string& path
        ) {

            if (path.empty())
                return nullptr;

            counter++;

            auto cached = index.find(path);

            if (cached != index.end()) {

                entries.splice(
                    entries.begin(),
                    entries,
                    cached->second
                );

                entries.front().lastUsed =
                    counter;

                return &entries.front();
            }

            auto bad = failed.find(path);

            if (bad != failed.end()) {

                auto elapsed =
                    std::chrono::duration_cast<
                        std::chrono::seconds
                    >(
                        Clock::now() -
                        bad->second
                    ).count();

                if (elapsed < 60)
                    return nullptr;

                failed.erase(bad);
            }

            int width = 0;
            int height = 0;
            int channels = 0;

            if (!stbi_info(
                path.c_str(),
                &width,
                &height,
                &channels
            )) {

                markFailed(path);

                return nullptr;
            }

            if (
                width <= 0 ||
                height <= 0 ||
                width > 1024 ||
                height > 1024
            ) {

                markFailed(path);

                return nullptr;
            }

            size_t bytes =
                static_cast<size_t>(width) *
                height * 3;

            if (bytes > maxMemory)
                return nullptr;

            trim(bytes);

            std::unique_ptr<
                unsigned char,
                decltype(&stbi_image_free)
            > data(

                stbi_load(
                    path.c_str(),
                    &width,
                    &height,
                    &channels,
                    3
                ),

                &stbi_image_free
            );

            if (!data) {

                markFailed(path);

                return nullptr;
            }

            if (
                width <= 0 ||
                height <= 0 ||
                width > 1024 ||
                height > 1024
            ) {

                markFailed(path);

                return nullptr;
            }

            bytes =
                static_cast<size_t>(width) *
                height * 3;

            if (bytes > maxMemory)
                return nullptr;

            Image image;

            image.path = path;
            image.width = width;
            image.height = height;
            image.lastUsed = counter;

            image.pixels.assign(
                data.get(),
                data.get() + bytes
            );

            data.reset();

            size_t allocated =
                image.pixels.capacity();

            if (allocated > maxMemory)
                return nullptr;

            trim(allocated);

            entries.push_front(
                std::move(image)
            );

            index.emplace(
                path,
                entries.begin()
            );

            usedMemory += allocated;

            return &entries.front();
        }

        bool draw(
            Scene2D& scene,
            const std::string& path,
            Renderer::Rectangle r
        ) {

            if (r.width <= 0 ||
                r.height <= 0)
                return false;

            int x1 = std::max(0, r.x);
            int y1 = std::max(0, r.y);

            int x2 = std::min(
                1920, r.x + r.width
            );

            int y2 = std::min(
                1080, r.y + r.height
            );

            if (x2 <= x1 || y2 <= y1)
                return false;

            const Image* image = get(path);

            if (!image)
                return false;

            int sw = image->width;
            int sh = image->height;

            if (sw <= 0 || sh <= 0)
                return false;

            size_t expected =
                static_cast<size_t>(sw) *
                sh * 3;

            if (image->pixels.size() < expected)
                return false;

            // Fill the rectangle while
            // preserving the aspect ratio.

            int cropX = 0;
            int cropY = 0;

            int cropWidth = sw;
            int cropHeight = sh;

            if (
                static_cast<int64_t>(sw) *
                    r.height >

                static_cast<int64_t>(sh) *
                    r.width
            ) {

                cropWidth = std::max(
                    1,
                    static_cast<int>(
                        static_cast<int64_t>(sh) *
                        r.width / r.height
                    )
                );

                cropX =
                    (sw - cropWidth) / 2;

            } else {

                cropHeight = std::max(
                    1,
                    static_cast<int>(
                        static_cast<int64_t>(sw) *
                        r.height / r.width
                    )
                );

                cropY =
                    (sh - cropHeight) / 2;
            }

            offsets.resize(x2 - x1);

            for (int px = x1; px < x2; px++) {

                int sx = cropX +

                    (px - r.x) *
                    cropWidth /
                    r.width;

                sx = std::clamp(
                    sx, 0, sw - 1
                );

                offsets[px - x1] =
                    static_cast<size_t>(sx) * 3;
            }

            const auto* pixels =
                image->pixels.data();

            for (int py = y1; py < y2; py++) {

                int sy = cropY +

                    (py - r.y) *
                    cropHeight /
                    r.height;

                sy = std::clamp(
                    sy, 0, sh - 1
                );

                const auto* row = pixels +

                    static_cast<size_t>(sy) *
                    sw * 3;

                for (int px = x1;
                     px < x2;
                     px++) {

                    const auto* pixel = row +
                        offsets[px - x1];

                    Color color = {

                        pixel[0],
                        pixel[1],
                        pixel[2]
                    };

                    scene.DrawPixel(
                        px,
                        py,
                        color
                    );
                }
            }

            return true;
        }

        void clear() {

            index.clear();

            entries.clear();

            failed.clear();

            usedMemory = 0;
            counter = 0;
        }

        size_t count() const {

            return entries.size();
        }

        size_t memoryUsage() const {

            return usedMemory;
        }

        size_t memoryLimit() const {

            return maxMemory;
        }

        size_t entryLimit() const {

            return maxEntries;
        }
    };
}
