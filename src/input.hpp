#pragma once

#include "controller.h"

// Reads the gamepad once per frame and reports "just pressed" and
// "repeat while held" (for the d-pad), because Controller::XPressed()
// and friends only say "held right now".

namespace Input {

    enum Button {
        B_X = 0,
        B_O,
        B_SQUARE,
        B_TRIANGLE,
        B_L1,
        B_R1,
        B_L3,
        B_UP,
        B_DOWN,
        B_LEFT,
        B_RIGHT,
        B_COUNT
    };

    struct State {

        bool held[B_COUNT] = {};
        bool previous[B_COUNT] = {};
        int heldFrames[B_COUNT] = {};

        void update(Controller& c) {

            for (int i = 0; i < B_COUNT; i++)
                previous[i] = held[i];

            held[B_X] = c.XPressed();
            held[B_O] = c.CirclePressed();
            held[B_SQUARE] = c.SquarePressed();
            held[B_TRIANGLE] = c.TrianglePressed();
            held[B_L1] = c.L1Pressed();
            held[B_R1] = c.R1Pressed();
            held[B_L3] = c.L3Pressed();
            held[B_UP] = c.DpadUpPressed();
            held[B_DOWN] = c.DpadDownPressed();
            held[B_LEFT] = c.DpadLeftPressed();
            held[B_RIGHT] = c.DpadRightPressed();

            for (int i = 0; i < B_COUNT; i++)
                heldFrames[i] = held[i] ? heldFrames[i] + 1 : 0;
        }

        // true only on the frame the button went down
        bool pressed(Button b) const {
            return held[b] && !previous[b];
        }

        // true on the first frame, then (after a pause) every few frames
        bool repeat(Button b) const {

            if (!held[b])
                return false;

            int f = heldFrames[b];

            if (f == 1)
                return true;

            return f > 20 && ((f - 20) % 4) == 0;
        }
    };
}
