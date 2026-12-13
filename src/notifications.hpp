#pragma once

#include <string>
#include <deque>
#include <algorithm>
#include <chrono>

namespace Notifications {

    enum Type {
        Success,
        Achievement,
        Error,
        Info
    };

    struct Message {

        Type type = Info;

        std::string title;
        std::string description;
    };

    class State {

    private:

        using Clock = std::chrono::steady_clock;

        std::deque<Message> pending;

        Message current;

        Clock::time_point started;

        bool visible = false;

        static constexpr int DURATION = 5000;

        void next() {

            if (pending.empty()) {

                visible = false;
                return;
            }

            current = pending.front();

            pending.pop_front();

            started = Clock::now();

            visible = true;
        }

    public:

        void push(
            Type type,
            const std::string& title,
            const std::string& description = ""
        ) {

            if (pending.size() >= 32)
                return;

            pending.push_back({
                type,
                title,
                description
            });

            if (!visible)
                next();
        }

        bool update() {

            if (!visible)
                return false;

            auto elapsed =
                std::chrono::duration_cast<
                    std::chrono::milliseconds
                >(
                    Clock::now() - started
                ).count();

            if (elapsed >= DURATION)
                next();

            return true;
        }

        bool active() const {

            return visible;
        }

        float progress() const {

            if (!visible)
                return 0.0f;

            auto elapsed =
                std::chrono::duration_cast<
                    std::chrono::milliseconds
                >(
                    Clock::now() - started
                ).count();

            return std::clamp(
                1.0f -
                static_cast<float>(elapsed) /
                DURATION,
                0.0f,
                1.0f
            );
        }

        void draw(Scene2D& scene) const {

            if (!visible)
                return;

            constexpr int X = 1280;
            constexpr int Y = 30;
            constexpr int W = 600;
            constexpr int H = 145;

            Color panel = {30, 30, 42};

            Color mark = {112, 69, 212};

            const char* symbol = "i";

            switch (current.type) {

                case Achievement:

                    mark = {212, 165, 65};
                    symbol = "A";
                    break;

                case Success:

                    mark = {34, 160, 100};
                    symbol = "+";
                    break;

                case Error:

                    mark = {220, 65, 75};
                    symbol = "!";
                    break;

                default:
                    break;
            }

            rectangle(
                scene,
                {X, Y, W, H},
                panel
            );

            rectangle(
                scene,
                {X, Y, 6, H},
                mark
            );

            rectangle(
                scene,
                {X + 20, Y + 25, 85, 85},
                mark
            );

            titleFont.drawCentered(
                scene,
                symbol,
                X + 20,
                Y + 83,
                85,
                white,
                mark
            );

            smallFont.draw(
                scene,
                current.title.c_str(),
                X + 125,
                Y + 45,
                white,
                panel,
                W - 145
            );

            smallFont.draw(
                scene,
                current.description.c_str(),
                X + 125,
                Y + 88,
                secondary,
                panel,
                W - 145
            );

            int remaining =
                static_cast<int>(
                    (W - 6) * progress()
                );

            if (remaining > 0) {

                rectangle(
                    scene,
                    {
                        X + 6,
                        Y + H - 5,
                        remaining,
                        5
                    },
                    mark
                );
            }
        }
    };
}
