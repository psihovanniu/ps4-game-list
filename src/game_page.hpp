#pragma once
#include "locales.hpp"

#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>

#include "text.hpp"

// Pure logic for the game page (no drawing, no globals):
// state, cleaning RAWG text, word wrap, status names.

namespace GamePage {

    constexpr int VISIBLE_LINES = 8;

    struct State {

        bool open = false;
        int gameId = 0;

        // where we came from, to restore on close
        int sourceTab = 0;
        int sourceSelected = 0;
        int sourceScroll = 0;

        int focus = 0;      // 0 = status button, 1 = favorite button
        int descLine = 0;   // first visible line of the description

        std::vector<std::string> lines;
    };

    inline const char* statusLabel(int status) {

        switch (status) {
            case 1: return Locale::get(Locale::Key::Planned);
            case 2: return Locale::get(Locale::Key::Playing);
            case 3: return Locale::get(Locale::Key::Completed);
            case 4: return Locale::get(Locale::Key::Dropped);
            default: return Locale::get(Locale::Key::Not_listed);
        }
    }

    inline int nextStatus(int status) {
        return (status + 1) % 5;
    }

    inline void appendUtf8(std::string& out, uint32_t cp) {

        if (cp < 0x80) {
            out += char(cp);
        } else if (cp < 0x800) {
            out += char(0xC0 | (cp >> 6));
            out += char(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += char(0xE0 | (cp >> 12));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        } else {
            out += char(0xF0 | (cp >> 18));
            out += char(0x80 | ((cp >> 12) & 0x3F));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        }
    }

    // Removes simple HTML tags and decodes common entities.
    inline std::string cleanText(const std::string& in) {

        std::string out;
        size_t i = 0;
        const size_t n = in.size();

        auto newline = [&out]() {

            size_t k = out.size();

            if (k == 0)
                return;

            if (k >= 2 && out[k - 1] == '\n' && out[k - 2] == '\n')
                return;

            out += '\n';
        };

        while (i < n) {

            char c = in[i];

            if (c == '<') {

                size_t end = in.find('>', i);

                if (end == std::string::npos)
                    break;

                std::string t;

                for (size_t k = i + 1; k < end; k++) {
                    char ch = in[k];
                    t += (ch >= 'A' && ch <= 'Z') ? char(ch + 32) : ch;
                }

                if (t.compare(0, 2, "br") == 0 ||
                    t.compare(0, 2, "/p") == 0 ||
                    t.compare(0, 3, "/li") == 0 ||
                    t.compare(0, 2, "/h") == 0 ||
                    t == "p" ||
                    t.compare(0, 2, "p ") == 0) {

                    newline();

                } else if (t == "li" || t.compare(0, 3, "li ") == 0) {

                    if (!out.empty() && out.back() != '\n')
                        out += '\n';

                    out += "- ";
                }

                i = end + 1;
                continue;
            }

            if (c == '&') {

                size_t semi = in.find(';', i);

                if (semi != std::string::npos && semi - i <= 10) {

                    std::string name = in.substr(i + 1, semi - i - 1);
                    bool ok = true;

                    if (name == "amp") out += '&';
                    else if (name == "lt") out += '<';
                    else if (name == "gt") out += '>';
                    else if (name == "quot") out += '"';
                    else if (name == "apos") out += '\'';
                    else if (name == "nbsp") out += ' ';
                    else if (!name.empty() && name[0] == '#') {

                        uint32_t cp = 0;
                        bool valid = name.size() > 1;

                        if (valid && (name[1] == 'x' || name[1] == 'X')) {

                            valid = name.size() > 2;

                            for (size_t k = 2; k < name.size() && valid; k++) {
                                char d = name[k];
                                if (d >= '0' && d <= '9') cp = cp * 16 + (d - '0');
                                else if (d >= 'a' && d <= 'f') cp = cp * 16 + (d - 'a' + 10);
                                else if (d >= 'A' && d <= 'F') cp = cp * 16 + (d - 'A' + 10);
                                else valid = false;
                            }

                        } else {

                            for (size_t k = 1; k < name.size() && valid; k++) {
                                char d = name[k];
                                if (d >= '0' && d <= '9') cp = cp * 10 + (d - '0');
                                else valid = false;
                            }
                        }

                        if (valid && cp > 0 && cp < 0x110000)
                            appendUtf8(out, cp);
                        else
                            ok = false;

                    } else {
                        ok = false;
                    }

                    if (ok) {
                        i = semi + 1;
                        continue;
                    }
                }
            }

            if (c == '\r') {
                i++;
                continue;
            }

            if (c == '\t')
                c = ' ';

            out += c;
            i++;
        }

        return out;
    }

    // Word wrap using the real font width. Breaks very long words by character.
    inline std::vector<std::string> wrapText(
        Text::Font& font,
        const std::string& text,
        int maxWidth
    ) {

        std::vector<std::string> lines;
        std::string line;

        size_t i = 0;
        const size_t n = text.size();

        while (i < n) {

            if (text[i] == '\n') {

                lines.push_back(line);
                line.clear();
                i++;
                continue;
            }

            if (text[i] == ' ') {
                i++;
                continue;
            }

            size_t j = i;

            while (j < n && text[j] != ' ' && text[j] != '\n')
                j++;

            std::string word = text.substr(i, j - i);
            i = j;

            std::string candidate = line.empty() ? word : line + " " + word;

            if (font.measure(candidate.c_str()) <= maxWidth) {
                line = candidate;
                continue;
            }

            if (!line.empty()) {
                lines.push_back(line);
                line.clear();
            }

            if (font.measure(word.c_str()) <= maxWidth) {
                line = word;
                continue;
            }

            std::string part;
            const char* p = word.c_str();

            while (*p) {

                const char* start = p;

                Text::nextChar(p);

                std::string ch(start, static_cast<size_t>(p - start));

                if (!part.empty() &&
                    font.measure((part + ch).c_str()) > maxWidth) {

                    lines.push_back(part);
                    part.clear();
                }

                part += ch;
            }

            line = part;
        }

        if (!line.empty())
            lines.push_back(line);

        while (!lines.empty() && lines.back().empty())
            lines.pop_back();

        return lines;
    }

    inline void openPage(
        State& s,
        Text::Font& font,
        int gameId,
        const std::string& description,
        int sourceTab,
        int sourceSelected,
        int sourceScroll,
        int wrapWidth
    ) {

        s.open = true;
        s.gameId = gameId;
        s.sourceTab = sourceTab;
        s.sourceSelected = sourceSelected;
        s.sourceScroll = sourceScroll;
        s.focus = 0;
        s.descLine = 0;
        s.lines = wrapText(font, cleanText(description), wrapWidth);
    }

    inline void closePage(State& s) {

        s.open = false;
        s.gameId = 0;
        s.focus = 0;
        s.descLine = 0;
        s.lines.clear();
    }

    inline void scrollDescription(State& s, int delta) {

        int maxFirst = std::max(
            0,
            static_cast<int>(s.lines.size()) - VISIBLE_LINES
        );

        s.descLine = std::max(0, std::min(s.descLine + delta, maxFirst));
    }
}
