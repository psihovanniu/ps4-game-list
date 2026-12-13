
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>
#include <memory>

#include "stb_image.h"
#include "graphics.h"
#include "renderer.hpp"

namespace Images {

    constexpr size_t CACHE_LIMIT = 48;

    struct Image {

        std::string path;

        int width = 0;
        int height = 0;

        uint64_t lastUsed = 0;

        std::vector<uint8_t> pixels;
    };

    class Cache {

    private:

        std::vector<Image> entries;

        uint64_t counter = 0;

        size_t maxEntries = 48;

        size_t maxMemory =
            32 * 1024 * 1024;

        void evictOldest() {

            if (entries.empty())
                return;

            auto oldest = std::min_element(
                entries.begin(),
                entries.end(),

                [](const Image& a,
                   const Image& b) {

                    return a.lastUsed <
                           b.lastUsed;
                }
            );

            entries.erase(oldest);
        }

        void trim(size_t incoming = 0) {

            while (!entries.empty() &&

                (
                    entries.size() >= maxEntries ||

                    memoryUsage() + incoming >
                        maxMemory
                )
            ) {

                evictOldest();
            }
        }

    public:

        Cache() {

            entries.reserve(CACHE_LIMIT);
        }

        void setPerformanceMode(bool enabled) {

            maxEntries = enabled ? 24 : 48;

            maxMemory = enabled
                ? 16 * 1024 * 1024
                : 32 * 1024 * 1024;

            while (!entries.empty() &&

                (
                    entries.size() > maxEntries ||

                    memoryUsage() > maxMemory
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

            for (auto& image : entries) {

                if (image.path == path) {

                    image.lastUsed = counter;

                    return &image;
                }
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

                return nullptr;
            }

            if (
                width <= 0 ||
                height <= 0 ||
                width > 1024 ||
                height > 1024
            ) {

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

            if (!data)
                return nullptr;

            if (
                width <= 0 ||
                height <= 0 ||
                width > 1024 ||
                height > 1024
            ) {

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

            trim(image.pixels.capacity());

            if (image.pixels.capacity() > maxMemory)
                return nullptr;

            entries.push_back(
                std::move(image)
            );

            return &entries.back();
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

            if (image->width <= 0 ||
                image->height <= 0)
                return false;

            size_t expected =
                static_cast<size_t>(image->width) *
                image->height * 3;

            if (image->pixels.size() < expected)
                return false;

            std::vector<size_t> offsets;

            offsets.reserve(x2 - x1);

            for (int px = x1; px < x2; px++) {

                int sx =
                    (px - r.x) *
                    image->width /
                    r.width;

                offsets.push_back(
                    static_cast<size_t>(sx) * 3
                );
            }

            for (int py = y1; py < y2; py++) {

                int sy =
                    (py - r.y) *
                    image->height /
                    r.height;

                size_t rowOffset =
                    static_cast<size_t>(sy) *
                    image->width * 3;

                for (int px = x1;
                     px < x2;
                     px++) {

                    size_t offset =
                        rowOffset +
                        offsets[px - x1];

                    Color color = {

                        image->pixels[offset],

                        image->pixels[offset + 1],

                        image->pixels[offset + 2]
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

            entries.clear();

            counter = 0;
        }

        size_t count() const {

            return entries.size();
        }

        size_t memoryUsage() const {

            size_t total = 0;

            for (const auto& image : entries) {

                total +=
                    image.pixels.capacity();
            }

            return total;
        }

        size_t memoryLimit() const {

            return maxMemory;
        }

        size_t entryLimit() const {

            return maxEntries;
        }
    };
}
