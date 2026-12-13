
#pragma once

#include <cstdint>
#include <vector>
#include <unordered_map>
#include <utility>
#include "graphics.h"

namespace Text {

    inline uint32_t nextChar(const char*& p) {
        uint32_t c = static_cast<unsigned char>(*p++);

        if (c < 0x80)
            return c;

        int count = 0;
        uint32_t result = 0;

        if ((c & 0xE0) == 0xC0) {
            count = 1;
            result = c & 0x1F;
        } else if ((c & 0xF0) == 0xE0) {
            count = 2;
            result = c & 0x0F;
        } else if ((c & 0xF8) == 0xF0) {
            count = 3;
            result = c & 0x07;
        } else {
            return 0xFFFD;
        }

        for (int i = 0; i < count; i++) {
            if (!*p)
                return 0xFFFD;

            uint32_t b = static_cast<unsigned char>(*p);

            if ((b & 0xC0) != 0x80)
                return 0xFFFD;

            p++;
            result = (result << 6) | (b & 0x3F);
        }

        return result;
    }

    struct Glyph {
        int width = 0;
        int height = 0;
        int left = 0;
        int top = 0;
        int advance = 0;

        std::vector<uint8_t> pixels;
    };

    class Font {

    private:

        FT_Face face = nullptr;

        std::unordered_map<uint32_t, Glyph> cache;

        static constexpr size_t CACHE_LIMIT = 512;

        const Glyph& getGlyph(uint32_t code) {

            auto found = cache.find(code);

            if (found != cache.end())
                return found->second;

            if (cache.size() >= CACHE_LIMIT)
                cache.clear();

            Glyph glyph;

            if (face &&
                FT_Load_Char(face, code, FT_LOAD_RENDER) == 0) {

                FT_GlyphSlot slot = face->glyph;

                if (slot) {

                    glyph.left = slot->bitmap_left;
                    glyph.top = slot->bitmap_top;
                    glyph.advance = slot->advance.x >> 6;

                    int w = slot->bitmap.width;
                    int h = slot->bitmap.rows;
                    int pitch = slot->bitmap.pitch;

                    if (w > 0 && h > 0 &&
                        w <= 512 && h <= 512 &&
                        slot->bitmap.buffer &&
                        slot->bitmap.pixel_mode == FT_PIXEL_MODE_GRAY &&
                        (pitch >= w || pitch <= -w)) {

                        glyph.width = w;
                        glyph.height = h;

                        glyph.pixels.resize(
                            static_cast<size_t>(w) * h
                        );

                        for (int y = 0; y < h; y++) {

                            const uint8_t* source =
                                pitch >= 0
                                ? slot->bitmap.buffer + y * pitch
                                : slot->bitmap.buffer +
                                    (h - 1 - y) * (-pitch);

                            for (int x = 0; x < w; x++) {
                                glyph.pixels[y * w + x] = source[x];
                            }
                        }
                    }
                }
            }

            return cache.emplace(
                code, std::move(glyph)
            ).first->second;
        }

        void drawGlyph(
            Scene2D& scene,
            uint32_t code,
            int x,
            int y,
            int clipLeft,
            int clipTop,
            int clipRight,
            int clipBottom,
            Color fg,
            Color bg
        ) {

            const Glyph& glyph = getGlyph(code);

            if (glyph.pixels.empty())
                return;

            int startX = x + glyph.left;
            int startY = y - glyph.top;

            for (int row = 0; row < glyph.height; row++) {

                int py = startY + row;

                if (py < clipTop ||
                    py >= clipBottom ||
                    py < 0 || py >= 1080)
                    continue;

                for (int col = 0; col < glyph.width; col++) {

                    int px = startX + col;

                    if (px < clipLeft ||
                        px >= clipRight ||
                        px < 0 || px >= 1920)
                        continue;

                    unsigned int alpha =
                        glyph.pixels[row * glyph.width + col];

                    if (!alpha)
                        continue;

                    Color color = {
                        static_cast<uint8_t>(
                            (fg.r * alpha +
                            bg.r * (255 - alpha)) / 255
                        ),
                        static_cast<uint8_t>(
                            (fg.g * alpha +
                            bg.g * (255 - alpha)) / 255
                        ),
                        static_cast<uint8_t>(
                            (fg.b * alpha +
                            bg.b * (255 - alpha)) / 255
                        )
                    };

                    scene.DrawPixel(px, py, color);
                }
            }
        }

    public:

        bool load(
            Scene2D& scene,
            const char* path,
            int size
        ) {
            cache.clear();

            return scene.InitFont(&face, path, size);
        }

        int measure(const char* text) {

            if (!face || !text)
                return 0;

            int width = 0;
            const char* p = text;

            while (*p && *p != '\n') {
                uint32_t code = nextChar(p);
                width += getGlyph(code).advance;
            }

            return width;
        }

        void draw(
            Scene2D& scene,
            const char* text,
            int x,
            int y,
            Color fg,
            Color bg,
            int maxWidth = 1920,
            int clipTop = 0,
            int clipBottom = 1080
        ) {

            if (!face || !text || maxWidth <= 0)
                return;

            int penX = x;
            int right = x + maxWidth;

            bool truncate = measure(text) > maxWidth;

            int ellipsisWidth = 0;

            if (truncate) {
                ellipsisWidth = getGlyph(0x2026).advance;

                if (ellipsisWidth > maxWidth)
                    return;
            }

            int limit = right - ellipsisWidth;

            const char* p = text;

            while (*p && *p != '\n') {

                uint32_t code = nextChar(p);
                int advance = getGlyph(code).advance;

                if (penX + advance > limit)
                    break;

                drawGlyph(
                    scene,
                    code,
                    penX,
                    y,
                    x,
                    clipTop,
                    right,
                    clipBottom,
                    fg,
                    bg
                );

                penX += advance;
            }

            if (truncate) {
                drawGlyph(
                    scene,
                    0x2026,
                    penX,
                    y,
                    x,
                    clipTop,
                    right,
                    clipBottom,
                    fg,
                    bg
                );
            }
        }

        void drawCentered(
            Scene2D& scene,
            const char* text,
            int x,
            int y,
            int width,
            Color fg,
            Color bg
        ) {

            if (!face || !text || width <= 0)
                return;

            int textWidth = measure(text);

            if (textWidth > width)
                textWidth = width;

            int startX = x + (width - textWidth) / 2;

            draw(
                scene,
                text,
                startX,
                y,
                fg,
                bg,
                width - (startX - x)
            );
        }

        size_t cachedGlyphs() const {
            return cache.size();
        }

        void clearCache() {
            cache.clear();
        }
    };
}
