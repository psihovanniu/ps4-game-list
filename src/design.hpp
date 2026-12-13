#pragma once

#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdint>

#include "graphics.h"
#include "renderer.hpp"

namespace Design {

    constexpr int THEME_COUNT = 6;

    struct Theme {

        const char* name;

        Color background;
        Color sidebar;
        Color card;
        Color border;

        Color accent;
        Color highlight;

        Color text;
        Color secondary;
        Color muted;
    };

    inline const Theme& getTheme(int index) {

        static const Theme themes[] = {

            {
                "Amethyst",
                {12, 12, 18},
                {20, 20, 29},
                {30, 30, 43},
                {44, 44, 59},
                {112, 69, 212},
                {167, 139, 250},
                {245, 245, 247},
                {185, 185, 201},
                {145, 145, 164}
            },

            {
                "PlayStation",
                {7, 14, 29},
                {12, 23, 43},
                {20, 36, 61},
                {35, 54, 82},
                {37, 99, 235},
                {147, 197, 253},
                {245, 248, 255},
                {185, 205, 230},
                {130, 153, 182}
            },

            {
                "Emerald",
                {9, 18, 15},
                {15, 29, 24},
                {23, 42, 34},
                {35, 59, 49},
                {5, 150, 105},
                {110, 231, 183},
                {241, 250, 246},
                {180, 210, 197},
                {125, 160, 146}
            },

            {
                "Crimson",
                {19, 9, 13},
                {32, 15, 22},
                {46, 23, 32},
                {65, 34, 45},
                {190, 40, 65},
                {251, 113, 133},
                {255, 245, 248},
                {220, 185, 195},
                {170, 125, 140}
            },

            {
                "Monochrome",
                {8, 8, 8},
                {18, 18, 18},
                {30, 30, 30},
                {48, 48, 48},
                {90, 90, 90},
                {225, 225, 225},
                {250, 250, 250},
                {190, 190, 190},
                {145, 145, 145}
            },

            {
                "Amber",
                {19, 14, 8},
                {30, 23, 14},
                {45, 34, 21},
                {64, 49, 31},
                {180, 110, 25},
                {251, 191, 85},
                {255, 249, 235},
                {220, 200, 168},
                {170, 148, 115}
            }
        };

        return themes[
            std::clamp(
                index, 0, THEME_COUNT - 1
            )
        ];
    }

    inline float clamp01(float value) {

        return std::clamp(
            value, 0.0f, 1.0f
        );
    }

    inline float easeOut(float value) {

        float t = 1.0f - clamp01(value);

        return 1.0f - t * t * t;
    }

    inline float smoothStep(float value) {

        float t = clamp01(value);

        return t * t * (3.0f - 2.0f * t);
    }

    inline int interpolate(
        int from,
        int to,
        float progress
    ) {

        return static_cast<int>(
            std::lround(
                from +
                (to - from) *
                clamp01(progress)
            )
        );
    }

    inline Renderer::Rectangle interpolateRect(
        Renderer::Rectangle from,
        Renderer::Rectangle to,
        float progress
    ) {

        return {
            interpolate(from.x, to.x, progress),
            interpolate(from.y, to.y, progress),

            interpolate(
                from.width,
                to.width,
                progress
            ),

            interpolate(
                from.height,
                to.height,
                progress
            )
        };
    }

    inline Renderer::Rectangle expand(
        Renderer::Rectangle r,
        int amount
    ) {

        return {
            r.x - amount,
            r.y - amount,
            r.width + amount * 2,
            r.height + amount * 2
        };
    }

    inline Renderer::Rectangle inset(
        Renderer::Rectangle r,
        int amount
    ) {

        amount = std::clamp(
            amount,
            0,
            std::max(
                0,
                std::min(r.width, r.height) / 2
            )
        );

        return {
            r.x + amount,
            r.y + amount,
            r.width - amount * 2,
            r.height - amount * 2
        };
    }

    class Animation {

    private:

        using Clock =
            std::chrono::steady_clock;

        Clock::time_point started;

        float from = 0.0f;
        float to = 0.0f;

        int duration = 180;

        bool running = false;

    public:

        float value = 0.0f;

        void reset(float target = 0.0f) {

            value = target;
            from = target;
            to = target;

            running = false;
        }

        void start(
            float target,
            int milliseconds = 180
        ) {

            update();

            from = value;
            to = target;

            duration = std::max(
                1, milliseconds
            );

            started = Clock::now();

            running = true;
        }

        bool active() const {

            return running;
        }

        bool update() {

            if (!running)
                return false;

            auto elapsed =
                std::chrono::duration_cast<
                    std::chrono::milliseconds
                >(
                    Clock::now() - started
                ).count();

            float progress = clamp01(
                static_cast<float>(elapsed) /
                duration
            );

            value =
                from +
                (to - from) *
                easeOut(progress);

            if (progress >= 1.0f) {

                value = to;

                running = false;
            }

            return true;
        }
    };

    struct State {

        int theme = 0;

        bool animations = true;

        Animation pageTransition;
        Animation selection;
        Animation sidebarTransition;

        const Theme& colors() const {

            return getTheme(theme);
        }

        void nextTheme() {

            theme =
                (theme + 1) % THEME_COUNT;
        }

        void changePage() {

            if (!animations) {

                pageTransition.reset(1.0f);
                return;
            }

            pageTransition.reset(0.0f);

            pageTransition.start(
                1.0f, 180
            );
        }

        void changeSelection() {

            if (!animations) {

                selection.reset(1.0f);
                return;
            }

            selection.reset(0.0f);

            selection.start(
                1.0f, 120
            );
        }

        bool update() {

            bool a = pageTransition.update();
            bool b = selection.update();
            bool c = sidebarTransition.update();

            return a || b || c;
        }
    };
}
