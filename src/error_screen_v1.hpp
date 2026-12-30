#pragma once
#include "locales.hpp"

#include <string>
#include <unistd.h>

namespace ErrorScreenV1 {

    inline int show(
        Scene2D& scene,
        const std::string& code,
        const std::string& message
    ) {

        const Color bg = {12, 12, 18};
        const Color panel = {30, 30, 43};
        const Color danger = {237, 116, 125};
        const Color text = {245, 245, 247};
        const Color hint = {185, 185, 201};

        for (int frame = 0; ; frame++) {

            scene.DrawRectangle(
                0, 0, 1920, 1080, bg
            );

            scene.DrawRectangle(
                260, 240, 1400, 600, panel
            );

            scene.DrawRectangle(
                260, 240, 1400, 8, danger
            );

            titleFont.drawCentered(
                scene,
                Locale::get(Locale::Key::PS4_Library_error),
                260, 340, 1400,
                danger, panel
            );

            regularFont.drawCentered(
                scene,
                message.c_str(),
                300, 450, 1320,
                text, panel
            );

            std::string errorCode =
                Locale::get(Locale::Key::Error_code) + code;

            smallFont.drawCentered(
                scene,
                errorCode.c_str(),
                300, 520, 1320,
                hint, panel
            );

            smallFont.drawCentered(
                scene,
                Locale::get(Locale::Key::Keep_your_save_files),
                300, 600, 1320,
                text, panel
            );

            smallFont.drawCentered(
                scene,
                Locale::get(Locale::Key::Log_data_ps4lib_boot_log),
                300, 670, 1320,
                hint, panel
            );

            smallFont.drawCentered(
                scene,
                Locale::get(Locale::Key::Close_the_app_via_the_PS4_menu),
                300, 760, 1320,
                hint, panel
            );

            scene.SubmitFlip(frame);
            scene.FrameWait(frame);
            scene.FrameBufferSwap();

            usleep(100000);
        }

        return 1;
    }
}
