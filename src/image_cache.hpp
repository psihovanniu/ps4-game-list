
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>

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

    public:

        Cache() {
            entries.reserve(CACHE_LIMIT);
        }

        const Image* get(
            const std::string& path
        ) {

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

            unsigned char* data = stbi_load(
                path.c_str(),
                &width,
                &height,
                &channels,
                3
            );

            if (!data)
                return nullptr;

            Image image;

            image.path = path;
            image.width = width;
            image.height = height;
            image.lastUsed = counter;

            size_t bytes =
                static_cast<size_t>(width)
                * height * 3;

            image.pixels.assign(
                data,
                data + bytes
            );

            stbi_image_free(data);

            if (entries.size() >= CACHE_LIMIT) {

                auto oldest = std::min_element(
                    entries.begin(),
                    entries.end(),

                    [](const Image& a,
                       const Image& b) {

                        return a.lastUsed
                            < b.lastUsed;
                    }
                );

                *oldest = std::move(image);

                return &(*oldest);
            }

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

            if (r.width <= 0 || r.height <= 0)
                return false;

            const Image* image = get(path);

            if (!image)
                return false;

            for (int y = 0; y < r.height; y++) {

                int py = r.y + y;

                if (py < 0 || py >= 1080)
                    continue;

                int sy =
                    y * image->height
                    / r.height;

                for (int x = 0; x < r.width; x++) {

                    int px = r.x + x;

                    if (px < 0 || px >= 1920)
                        continue;

                    int sx =
                        x * image->width
                        / r.width;

                    size_t offset =
                        (
                            sy * image->width
                            + sx
                        ) * 3;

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

                total += image.pixels.capacity();
            }

            return total;
        }
    };
}
