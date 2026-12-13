#pragma once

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

        } else if (cp <= 0x10FFFF) {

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

    inline std::wstring toWide(
        const std::string& text
    ) {

        std::wstring result;

        size_t i = 0;

        while (i < text.size()) {

            uint32_t cp =
                static_cast<unsigned char>(
                    text[i++]
                );

            int extra = 0;

            if (cp < 0x80) {
                extra = 0;
            } else if ((cp & 0xE0) == 0xC0) {
                cp &= 0x1F;
                extra = 1;
            } else if ((cp & 0xF0) == 0xE0) {
                cp &= 0x0F;
                extra = 2;
            } else if ((cp & 0xF8) == 0xF0) {
                cp &= 0x07;
                extra = 3;
            } else {
                result += wchar_t(0xFFFD);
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

                cp = (cp << 6) | (b & 0x3F);
            }

            if (!valid ||
                cp > 0x10FFFF ||
                (cp >= 0xD800 && cp <= 0xDFFF)) {

                result += wchar_t(0xFFFD);
                continue;
            }

            if (sizeof(wchar_t) == 2 &&
                cp > 0xFFFF) {

                cp -= 0x10000;

                result += static_cast<wchar_t>(
                    0xD800 | (cp >> 10)
                );

                result += static_cast<wchar_t>(
                    0xDC00 | (cp & 0x3FF)
                );

            } else {

                result += static_cast<wchar_t>(cp);
            }
        }

        return result;
    }

    inline std::string toUtf8(
        const wchar_t* text,
        size_t capacity
    ) {

        std::string result;

        if (!text)
            return result;

        for (size_t i = 0;
             i < capacity && text[i];
             i++) {

            uint32_t cp =
                static_cast<uint32_t>(text[i]);

            if (cp >= 0xD800 &&
                cp <= 0xDBFF &&
                i + 1 < capacity) {

                uint32_t low =
                    static_cast<uint32_t>(
                        text[i + 1]
                    );

                if (low >= 0xDC00 &&
                    low <= 0xDFFF) {

                    cp = 0x10000 +
                        ((cp - 0xD800) << 10) +
                        (low - 0xDC00);

                    i++;
                }
            }

            if (cp > 0x10FFFF ||
                (cp >= 0xD800 && cp <= 0xDFFF)) {

                cp = 0xFFFD;
            }

            appendUtf8(result, cp);
        }

        return result;
    }

    class State {

    private:

        static constexpr size_t CAPACITY = 513;

        std::array<wchar_t, CAPACITY> buffer{};

        std::wstring title;
        std::wstring placeholder;

        OrbisImeDialogSetting param{};

        bool moduleLoaded = false;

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

            uint32_t maxLength = 100;

            switch (target) {

                case Search:

                    title = L"Поиск игры";
                    placeholder = L"Название игры";
                    maxLength = 100;
                    break;

                case ProfileName:

                    title = L"Имя игрока";
                    placeholder = L"Введите имя";
                    maxLength = 32;
                    break;

                case GameNotes:

                    title = L"Личные заметки";
                    placeholder = L"Напишите заметку";
                    maxLength = 512;
                    break;

                default:
                    return false;
            }

            buffer.fill(0);

            std::wstring initialWide =
                toWide(initial);

            size_t count = std::min(
                initialWide.size(),
                static_cast<size_t>(maxLength)
            );

            if (count > 0 &&
                initialWide[count - 1] >= 0xD800 &&
                initialWide[count - 1] <= 0xDBFF) {

                count--;
            }

            for (size_t i = 0; i < count; i++)
                buffer[i] = initialWide[i];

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

            param.inputTextBuffer = buffer.data();

            param.posx = 960.0f;
            param.posy = 540.0f;

            param.horizontalAlignment =
                ORBIS_H_CENTER;

            param.verticalAlignment =
                ORBIS_V_CENTER;

            param.title = title.c_str();

            param.placeholder =
                placeholder.c_str();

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

            if (status == ORBIS_DIALOG_STATUS_RUNNING)
                return Running;

            if (status != ORBIS_DIALOG_STATUS_STOPPED) {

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

            buffer[CAPACITY - 1] = 0;

            bool accepted =
                result.endstatus == ORBIS_DIALOG_OK;

            if (accepted) {

                value = toUtf8(
                    buffer.data(),
                    buffer.size()
                );
            }

            int termResult = sceImeDialogTerm();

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
