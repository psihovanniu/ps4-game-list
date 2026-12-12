#include <sstream>
#include <cstdio>
#include "graphics.h"

std::stringstream debugLogStream;

Scene2D::~Scene2D() {
}

// Early marker: proves the program started and static initialization ran.
namespace {

    struct EarlyMarker {

        EarlyMarker() {

            FILE* f = std::fopen("/data/ps4lib_early.log", "w");

            if (f) {
                std::fputs("static init reached\n", f);
                std::fclose(f);
            }
        }
    };

    EarlyMarker earlyMarker;
}
