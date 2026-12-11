#pragma once

#include <cstdint>
#include "ui.hpp"

namespace Renderer {

    struct Rectangle {
        int x;
        int y;
        int width;
        int height;
    };

    constexpr int SCREEN_WIDTH = 1920;
    constexpr int SCREEN_HEIGHT = 1080;

    constexpr int SIDEBAR_EXPANDED = 340;
    constexpr int SIDEBAR_COLLAPSED = 120;

    constexpr int PADDING = 40;
    constexpr int HEADER_HEIGHT = 210;
    constexpr int FOOTER_HEIGHT = 80;
    constexpr int CARD_GAP = 20;

    constexpr int VISIBLE_ROWS = 2;

    class Layout {
    public:

        bool collapsed = false;

        void toggleSidebar() {
            collapsed = !collapsed;
        }

        int sidebarWidth() const {
            return collapsed
                ? SIDEBAR_COLLAPSED
                : SIDEBAR_EXPANDED;
        }

        int columns() const {
            return collapsed ? 7 : 6;
        }

        int contentX() const {
            return sidebarWidth() + PADDING;
        }

        int contentWidth() const {
            return SCREEN_WIDTH
                - sidebarWidth()
                - PADDING * 2;
        }

        int cardWidth() const {
            return (
                contentWidth()
                - CARD_GAP * (columns() - 1)
            ) / columns();
        }

        int cardHeight() const {
            return cardWidth() * 3 / 2;
        }

        Rectangle sidebar() const {
            return {
                0, 0,
                sidebarWidth(),
                SCREEN_HEIGHT
            };
        }

        Rectangle navigationItem(int index) const {
            return {
                16,
                220 + index * 90,
                sidebarWidth() - 32,
                72
            };
        }

        Rectangle searchBar() const {
            return {
                contentX(),
                115,
                contentWidth(),
                65
            };
        }

        Rectangle cover(int index) const {
            int column = index % columns();
            int row = index / columns();

            return {
                contentX()
                    + column * (cardWidth() + CARD_GAP),

                HEADER_HEIGHT
                    + row * (cardHeight() + CARD_GAP),

                cardWidth(),
                cardHeight()
            };
        }

        Rectangle avatar() const {
            return {
                24,
                SCREEN_HEIGHT - 120,
                72,
                72
            };
        }

        Rectangle footer() const {
            return {
                sidebarWidth(),
                SCREEN_HEIGHT - FOOTER_HEIGHT,
                SCREEN_WIDTH - sidebarWidth(),
                FOOTER_HEIGHT
            };
        }
    };
}
