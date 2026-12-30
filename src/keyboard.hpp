#pragma once
#include "locales.hpp"

#include <cstdint>
#include <string>
#include <algorithm>
#include <array>
#include <cwchar>

#include <orbis/ImeDialog.h>
#include <orbis/Sysmodule.h>

namespace Keyboard {

    enum Purpose {
        None = 0,
        Search,
        ProfileName,
        GameNotes
    };

    enum Result {
        Idle = 0,
        Running,
        Accepted,
        Cancelled,
        Failed
    };

    inline void appendUtf8(
        std::string& out,
        uint32_t cp
    ) {

        if (cp > 0x10FFFF ||
            (cp >= 0xD800 && cp <= 0xDFFF)) {

            cp = 0xFFFD;
        }

        if (cp <= 0x7F) {

            out += static_cast<char>(cp);

        } else if (cp <= 0x7FF) {

            out += static_cast<char>(
                0xC0 | (cp >> 6)
            );

            out += static_cast<char>(
                0x80 | (cp & 0x3F)
            );

        } else if (cp <= 0xFFFF) {

            out += static_cast<char>(
                0xE0 | (cp >> 12)
            );

            out += static_cast<char>(
                0x80 | ((cp >> 6) & 0x3F)
            );

            out += static_cast<char>(
                0x80 | (cp & 0x3F)
            );

        } else {

            out += static_cast<char>(
                0xF0 | (cp >> 18)
            );

            out += static_cast<char>(
                0x80 | ((cp >> 12) & 0x3F)
            );

            out += static_cast<char>(
                0x80 | ((cp >> 6) & 0x3F)
            );

            out += static_cast<char>(
                0x80 | (cp & 0x3F)
            );
        }
    }

    inline std::u16string toUtf16(
        const std::string& text
    ) {

        std::u16string result;

        size_t i = 0;

        while (i < text.size()) {

            uint32_t cp =
                static_cast<unsigned char>(
                    text[i++]
                );

            int extra = 0;
            uint32_t minimum = 0;

            if (cp < 0x80) {

                extra = 0;

            } else if ((cp & 0xE0) == 0xC0) {

                cp &= 0x1F;
                extra = 1;
                minimum = 0x80;

            } else if ((cp & 0xF0) == 0xE0) {

                cp &= 0x0F;
                extra = 2;
                minimum = 0x800;

            } else if ((cp & 0xF8) == 0xF0) {

                cp &= 0x07;
                extra = 3;
                minimum = 0x10000;

            } else {

                result += char16_t(0xFFFD);
                continue;
            }

            bool valid = true;

            for (int j = 0; j < extra; j++) {

                if (i >= text.size()) {

                    valid = false;
                    break;
                }

                uint32_t b =
                    static_cast<unsigned char>(
                        text[i]
                    );

                if ((b & 0xC0) != 0x80) {

                    valid = false;
                    break;
                }

                i++;

                cp = (cp << 6) |
                     (b & 0x3F);
            }

            if (!valid ||
                cp < minimum ||
                cp > 0x10FFFF ||
                (cp >= 0xD800 && cp <= 0xDFFF)) {

                result += char16_t(0xFFFD);
                continue;
            }

            if (cp > 0xFFFF) {

                cp -= 0x10000;

                result += static_cast<char16_t>(
                    0xD800 | (cp >> 10)
                );

                result += static_cast<char16_t>(
                    0xDC00 | (cp & 0x3FF)
                );

            } else {

                result += static_cast<char16_t>(cp);
            }
        }

        return result;
    }

    inline std::string toUtf8(
        const char16_t* text,
        size_t capacity
    ) {

        std::string result;

        if (!text)
            return result;

        for (size_t i = 0;
             i < capacity && text[i] != 0;
             i++) {

            uint32_t cp = text[i];

            if (cp >= 0xD800 &&
                cp <= 0xDBFF) {

                if (i + 1 < capacity) {

                    uint32_t low = text[i + 1];

                    if (low >= 0xDC00 &&
                        low <= 0xDFFF) {

                        cp = 0x10000 +
                            ((cp - 0xD800) << 10) +
                            (low - 0xDC00);

                        i++;

                    } else {

                        cp = 0xFFFD;
                    }

                } else {

                    cp = 0xFFFD;
                }
            }

            appendUtf8(result, cp);
        }

        return result;
    }

    class State {

    private:

        static constexpr size_t CAPACITY = 513;

        alignas(wchar_t)
        std::array<char16_t, CAPACITY> buffer{};

        alignas(wchar_t)
        std::array<char16_t, 128> title{};

        alignas(wchar_t)
        std::array<char16_t, 128> placeholder{};

        OrbisImeDialogSetting param{};

        bool moduleLoaded = false;

        uint32_t maxLength = 100;

        template<size_t N>
        void copyText(
            std::array<char16_t, N>& destination,
            const std::u16string& source
        ) {

            destination.fill(0);

            size_t count = std::min(
                source.size(),
                N - 1
            );

            if (count > 0 &&
                source[count - 1] >= 0xD800 &&
                source[count - 1] <= 0xDBFF) {

                count--;
            }

            std::copy_n(
                source.begin(),
                count,
                destination.begin()
            );
        }

    public:

        bool active = false;

        Purpose purpose = None;

        int gameId = 0;
        int lastError = 0;

        std::string value;

        bool open(
            int userId,
            Purpose target,
            const std::string& initial = "",
            int targetGameId = 0
        ) {

            if (active || target == None)
                return false;

            lastError = 0;
            value.clear();

            if (!moduleLoaded) {

                int rc = sceSysmoduleLoadModule(
                    ORBIS_SYSMODULE_IME_DIALOG
                );

                if (rc < 0) {

                    lastError = rc;
                    return false;
                }

                moduleLoaded = true;
            }

            switch (target) {

                case Search:

                    copyText(
                        title,
                        toUtf16(Locale::get(Locale::Key::Find_game))
                    );

                    copyText(
                        placeholder,
                        toUtf16(Locale::get(Locale::Key::Game_title))
                    );

                    maxLength = 100;

                    break;

                case ProfileName:

                    copyText(
                        title,
                        toUtf16(Locale::get(Locale::Key::Player_name))
                    );

                    copyText(
                        placeholder,
                        toUtf16(Locale::get(Locale::Key::Enter_name))
                    );

                    maxLength = 32;

                    break;

                case GameNotes:

                    copyText(
                        title,
                        toUtf16(Locale::get(Locale::Key::Personal_notes))
                    );

                    copyText(
                        placeholder,
                        toUtf16(Locale::get(Locale::Key::Write_a_note))
                    );

                    maxLength = 512;

                    break;

                default:
                    return false;
            }

            buffer.fill(0);

            std::u16string initialText =
                toUtf16(initial);

            size_t count = std::min(
                initialText.size(),
                static_cast<size_t>(maxLength)
            );

            if (count > 0 &&
                initialText[count - 1] >= 0xD800 &&
                initialText[count - 1] <= 0xDBFF) {

                count--;
            }

            std::copy_n(
                initialText.begin(),
                count,
                buffer.begin()
            );

            buffer[count] = 0;

            param = OrbisImeDialogSetting{};

            param.userId =
                static_cast<uint32_t>(userId);

            param.type = ORBIS_TYPE_DEFAULT;

            param.supportedLanguages = 0;

            param.enterLabel =
                target == Search
                    ? ORBIS_BUTTON_LABEL_SEARCH
                    : ORBIS_BUTTON_LABEL_DEFAULT;

            param.inputMethod = ORBIS__DEFAULT;

            param.option = 0;

            param.maxTextLength = maxLength;

            param.inputTextBuffer =
                reinterpret_cast<wchar_t*>(
                    buffer.data()
                );

            param.posx = 960.0f;
            param.posy = 540.0f;

            param.horizontalAlignment =
                ORBIS_H_CENTER;

            param.verticalAlignment =
                ORBIS_V_CENTER;

            param.title =
                reinterpret_cast<const wchar_t*>(
                    title.data()
                );

            param.placeholder =
                reinterpret_cast<const wchar_t*>(
                    placeholder.data()
                );

            int rc = sceImeDialogInit(
                &param,
                nullptr
            );

            if (rc < 0) {

                lastError = rc;
                return false;
            }

            purpose = target;
            gameId = targetGameId;
            active = true;

            return true;
        }

        Result update() {

            if (!active)
                return Idle;

            OrbisDialogStatus status =
                sceImeDialogGetStatus();

            if (status ==
                ORBIS_DIALOG_STATUS_RUNNING) {

                return Running;
            }

            if (status !=
                ORBIS_DIALOG_STATUS_STOPPED) {

                sceImeDialogTerm();

                active = false;

                return Failed;
            }

            OrbisDialogResult result{};

            int rc = sceImeDialogGetResult(
                &result
            );

            if (rc < 0) {

                lastError = rc;

                sceImeDialogTerm();

                active = false;

                return Failed;
            }

            buffer[maxLength] = 0;
            buffer[CAPACITY - 1] = 0;

            bool accepted =
                result.endstatus ==
                ORBIS_DIALOG_OK;

            if (accepted) {

                value = toUtf8(
                    buffer.data(),
                    maxLength + 1
                );
            }

            int termResult =
                sceImeDialogTerm();

            active = false;

            if (termResult < 0) {

                lastError = termResult;

                return Failed;
            }

            return accepted
                ? Accepted
                : Cancelled;
        }

        void resetResult() {

            if (active)
                return;

            purpose = None;
            gameId = 0;

            value.clear();
        }
    };
}
