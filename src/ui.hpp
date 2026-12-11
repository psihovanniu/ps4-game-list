#pragma once
#include <cstdint>

namespace UI {

    constexpr int WIDTH = 1920;
    constexpr int HEIGHT = 1080;

    constexpr uint32_t BACKGROUND = 0xFF101018;
    constexpr uint32_t SIDEBAR = 0xFF181822;
    constexpr uint32_t CARD = 0xFF222230;
    constexpr uint32_t ACCENT = 0xFF8B5CF6;
    constexpr uint32_t TEXT = 0xFFF5F5F7;
    constexpr uint32_t SECONDARY = 0xFF9999AA;

    constexpr int COVER_WIDTH = 210;
    constexpr int COVER_HEIGHT = 315;
    constexpr int COVER_GAP = 24;
    constexpr int COLUMNS = 6;
    constexpr int CACHE_LIMIT = 48;

    enum class Tab {
        Home,
        Catalog,
        Library,
        Profile
    };

    struct State {
        Tab tab = Tab::Home;
        int selectedGame = 0;
        int scrollOffset = 0;
        bool needsRedraw = true;
        bool performanceMode = false;
        bool showFPS = true;
    };

    inline const char* tabName(Tab tab) {
        switch (tab) {
            case Tab::Home:
                return "Главная";
            case Tab::Catalog:
                return "Каталог";
            case Tab::Library:
                return "Библиотека";
            case Tab::Profile:
                return "Профиль";
        }

        return "";
    }
}
