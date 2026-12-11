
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

    constexpr int SIDEBAR_EXPANDED = 375;
    constexpr int SIDEBAR_COLLAPSED = 120;

    constexpr int PADDING = 45;
    constexpr int HEADER_HEIGHT = 240;
    constexpr int FOOTER_HEIGHT = 108;

    constexpr int CARD_GAP = 21;
    constexpr int VISIBLE_ROWS = 2;

    namespace Palette {

        constexpr uint32_t Background = 0xFF101018;
        constexpr uint32_t Sidebar    = 0xFF181822;
        constexpr uint32_t Card       = 0xFF222230;
        constexpr uint32_t Border     = 0xFF30303D;

        constexpr uint32_t Accent     = 0xFF7045D4;
        constexpr uint32_t Highlight  = 0xFFA78BFA;

        constexpr uint32_t Text       = 0xFFF5F5F7;
        constexpr uint32_t Secondary  = 0xFFB9B9C9;
        constexpr uint32_t Muted      = 0xFF9999AA;

        constexpr uint32_t ButtonX    = 0xFF719AFF;
        constexpr uint32_t ButtonO    = 0xFFED747D;
        constexpr uint32_t ButtonL3   = 0xFFC4B5FD;

    }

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

            int widthLimit =
                (contentWidth()
                - CARD_GAP * (columns() - 1))
                / columns();

            int availableHeight =
                SCREEN_HEIGHT
                - HEADER_HEIGHT
                - FOOTER_HEIGHT
                - 36;

            int heightLimit =
                (availableHeight
                - CARD_GAP) / VISIBLE_ROWS;

            int widthFromHeight =
                heightLimit * 2 / 3;

            return widthLimit < widthFromHeight
                ? widthLimit
                : widthFromHeight;
        }

        int cardHeight() const {
            return cardWidth() * 3 / 2;
        }

        int gridWidth() const {
            return columns() * cardWidth()
                + (columns() - 1) * CARD_GAP;
        }

        int gridX() const {
            return contentX()
                + (contentWidth() - gridWidth()) / 2;
        }

        Rectangle sidebar() const {
            return {
                0,
                0,
                sidebarWidth(),
                SCREEN_HEIGHT
            };
        }

        Rectangle navigationItem(int index) const {
            return {
                27,
                198 + index * 102,
                sidebarWidth() - 54,
                87
            };
        }

        Rectangle header() const {
            return {
                contentX(),
                35,
                contentWidth(),
                70
            };
        }

        Rectangle searchBar() const {
            return {
                contentX(),
                126,
                contentWidth(),
                69
            };
        }

        Rectangle cover(int index) const {

            int column = index % columns();
            int row = index / columns();

            return {
                gridX() + column *
                    (cardWidth() + CARD_GAP),

                HEADER_HEIGHT + row *
                    (cardHeight() + CARD_GAP),

                cardWidth(),
                cardHeight()
            };
        }

        Rectangle avatar() const {

            return {
                collapsed ? 24 : 42,
                SCREEN_HEIGHT - 132,
                78,
                78
            };
        }

        Rectangle profileText() const {
            return {
                141,
                SCREEN_HEIGHT - 132,
                collapsed ? 0 : sidebarWidth() - 165,
                78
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

        Rectangle footerItem(int index) const {

            int itemWidth = contentWidth() / 4;

            return {
                contentX() + index * itemWidth,
                SCREEN_HEIGHT - FOOTER_HEIGHT,
                itemWidth,
                FOOTER_HEIGHT
            };
        }

        Rectangle homeAction(int index) const {

            int gap = 30;
            int width = (contentWidth() - gap) / 2;

            return {
                contentX() + index * (width + gap),
                129,
                width,
                195
            };
        }

        Rectangle homeCover(int section, int index) const {

            constexpr int count = 8;
            constexpr int gap = 24;

            int width =
                (contentWidth() - gap * (count - 1))
                / count;

            if (width > 154)
                width = 154;

            int height = width * 3 / 2;

            int totalWidth =
                width * count + gap * (count - 1);

            int startX = contentX()
                + (contentWidth() - totalWidth) / 2;

            return {
                startX + index * (width + gap),
                408 + section * 297,
                width,
                height
            };
        }
    };
}
