#pragma once
#include "locales.hpp"

#include <algorithm>
#include <array>
#include <vector>

#include "renderer.hpp"

namespace Navigation {

    enum Page {

        Home = 0,
        Catalog,
        Library,
        Collections,
        History,
        Profile,
        Settings,

        PageCount
    };

    inline const char* pageName(int page) {

        switch (page) {

            case Home:
                return Locale::get(Locale::Key::Home);

            case Catalog:
                return Locale::get(Locale::Key::Catalog);

            case Library:
                return Locale::get(Locale::Key::Library);

            case Collections:
                return Locale::get(Locale::Key::Collections);

            case History:
                return Locale::get(Locale::Key::History);

            case Profile:
                return Locale::get(Locale::Key::Profile);

            case Settings:
                return Locale::get(Locale::Key::Settings);

            default:
                return "";
        }
    }

    struct Position {

        int selected = 0;
        int scrollRow = 0;

        int section = 0;
    };

    struct State {

        int activePage = Home;

        bool sidebarFocused = false;
        bool sidebarCollapsed = false;

        std::array<Position, PageCount>
            positions{};

        Position& current() {

            return positions[activePage];
        }

        const Position& current() const {

            return positions[activePage];
        }

        bool changePage(int page) {

            if (page < 0 ||
                page >= PageCount ||
                page == activePage)
                return false;

            activePage = page;

            sidebarFocused = false;

            return true;
        }

        bool nextPage(int direction) {

            int step = direction < 0 ? -1 : 1;

            int next =
                (activePage + step + PageCount)
                % PageCount;

            return changePage(next);
        }

        void toggleSidebar() {

            sidebarCollapsed =
                !sidebarCollapsed;
        }

        void resetPosition() {

            current() = Position{};
        }
    };

    class Grid {

    public:

        int selected = 0;
        int scrollRow = 0;

        int columns = 5;
        int visibleRows = 2;

        int count = 0;

        void configure(
            int itemCount,
            int columnCount,
            int rowCount = 2
        ) {

            count = std::max(0, itemCount);

            columns = std::max(
                1, columnCount
            );

            visibleRows = std::max(
                1, rowCount
            );

            updateScroll();
        }

        void updateScroll() {

            if (count == 0) {

                selected = 0;
                scrollRow = 0;

                return;
            }

            selected = std::clamp(
                selected, 0, count - 1
            );

            int row = selected / columns;

            if (row < scrollRow)
                scrollRow = row;

            if (row >= scrollRow + visibleRows)
                scrollRow =
                    row - visibleRows + 1;

            int totalRows =
                (count + columns - 1)
                / columns;

            scrollRow = std::clamp(
                scrollRow,
                0,
                std::max(
                    0,
                    totalRows - visibleRows
                )
            );
        }

        bool move(int dx, int dy) {

            if (count == 0)
                return false;

            int old = selected;

            selected +=
                dx + dy * columns;

            updateScroll();

            return selected != old;
        }

        int firstVisible() const {

            return scrollRow * columns;
        }

        int visibleCount() const {

            return std::min(
                columns * visibleRows,
                std::max(
                    0,
                    count - firstVisible()
                )
            );
        }

        void reset() {

            selected = 0;
            scrollRow = 0;
        }
    };

    class Layout {

    public:

        static constexpr int WIDTH = 1920;
        static constexpr int HEIGHT = 1080;

        static constexpr int FOOTER = 80;

        static constexpr int GAP = 24;
        static constexpr int PADDING = 40;

        bool collapsed = false;

        int sidebarWidth() const {

            return collapsed ? 100 : 300;
        }

        int contentX() const {

            return sidebarWidth() + PADDING;
        }

        int contentWidth() const {

            return WIDTH -
                sidebarWidth() -
                PADDING * 2;
        }

        int columns() const {

            return collapsed ? 6 : 5;
        }

        Renderer::Rectangle sidebar() const {

            return {
                0,
                0,
                sidebarWidth(),
                HEIGHT
            };
        }

        Renderer::Rectangle navigationItem(
            int index
        ) const {

            return {
                16,
                160 + index * 91,
                sidebarWidth() - 32,
                70
            };
        }

        Renderer::Rectangle header() const {

            return {
                contentX(),
                35,
                contentWidth(),
                65
            };
        }

        Renderer::Rectangle search() const {

            return {
                contentX(),
                120,
                contentWidth(),
                65
            };
        }

        Renderer::Rectangle filters() const {

            return {
                contentX(),
                200,
                contentWidth(),
                50
            };
        }

        int cardWidth() const {

            int widthLimit =

                (
                    contentWidth() -
                    GAP * (columns() - 1)
                ) / columns();

            int availableHeight =
                HEIGHT - FOOTER - 280;

            int heightLimit =
                (availableHeight - GAP) / 2;

            return std::min(
                widthLimit,
                heightLimit * 2 / 3
            );
        }

        int cardHeight() const {

            return cardWidth() * 3 / 2;
        }

        int gridWidth() const {

            return
                columns() * cardWidth() +
                (columns() - 1) * GAP;
        }

        Renderer::Rectangle cover(
            int index
        ) const {

            int column = index % columns();
            int row = index / columns();

            int startX =
                contentX() +
                (contentWidth() - gridWidth()) / 2;

            return {

                startX +
                    column * (cardWidth() + GAP),

                265 +
                    row * (cardHeight() + GAP),

                cardWidth(),
                cardHeight()
            };
        }

        Renderer::Rectangle hero() const {

            return {
                contentX(),
                125,
                contentWidth(),
                340
            };
        }

        Renderer::Rectangle homeCover(
            int index
        ) const {

            constexpr int COUNT = 7;

            int width = std::min(
                190,
                (
                    contentWidth() -
                    GAP * (COUNT - 1)
                ) / COUNT
            );

            int total =
                width * COUNT +
                GAP * (COUNT - 1);

            int startX =
                contentX() +
                (contentWidth() - total) / 2;

            return {
                startX + index * (width + GAP),
                600,
                width,
                width * 3 / 2
            };
        }

        Renderer::Rectangle avatar() const {

            return {
                collapsed ? 18 : 28,
                HEIGHT - 115,
                64,
                64
            };
        }

        Renderer::Rectangle profileText() const {

            return {
                110,
                HEIGHT - 115,
                collapsed
                    ? 0
                    : sidebarWidth() - 130,
                64
            };
        }

        Renderer::Rectangle footer() const {

            return {
                sidebarWidth(),
                HEIGHT - FOOTER,
                WIDTH - sidebarWidth(),
                FOOTER
            };
        }

        Renderer::Rectangle panel(
            int y,
            int height
        ) const {

            return {
                contentX(),
                y,
                contentWidth(),
                height
            };
        }
    };
}
