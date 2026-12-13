import subprocess
import sys
import re

from pathlib import Path


# Restore the incomplete main.cpp first.

subprocess.run(
    [sys.executable, "scripts/repair_main.py"],
    check=True
)


def replace_once(text, old, new):

    if text.count(old) != 1:

        raise RuntimeError(
            f"Expected exactly one match: {old[:80]}"
        )

    return text.replace(old, new, 1)


main_path = Path("src/main.cpp")
profile_path = Path("src/views_profile.hpp")

main = main_path.read_text(encoding="utf-8")
profile = profile_path.read_text(encoding="utf-8")


# Fix header declarations.

main = replace_once(
    main,
    '#include "views_profile.hpp"',
    '''void rectangle(
    Scene2D& scene,
    Renderer::Rectangle r,
    Color color
);

void drawHeader(
    Scene2D& scene,
    const char* name
);

#include "views_profile.hpp"'''
)


# Apply performance settings.

main = replace_once(
    main,
    "void applyTheme() {",
    """void applyTheme() {

    imageCache.setPerformanceMode(
        libraryStore.settings.performanceMode
    );
"""
)

main = replace_once(
    main,
    "imageCache.clear();",
    """imageCache.setPerformanceMode(
                        settings.performanceMode
                    );"""
)


# Hide the unfinished FPS option.

main, count = re.subn(
    r"case 2:\s*settings\.showFPS\s*="
    r"\s*!settings\.showFPS;\s*"
    r"saveLibrary\(\);\s*break;\s*case 3:",
    "case 2:",
    main
)

assert count == 1, "FPS handler not found"


main, count = re.subn(
    r"case 4:(\s*profileView\.message)",
    r"case 3:\1",
    main
)

assert count == 1


main, count = re.subn(
    r"case 5:(\s*profileView\.confirmRestore)",
    r"case 4:\1",
    main
)

assert count == 1


main = replace_once(
    main,
    "profileView.selected, 0, 5",
    "profileView.selected, 0, 4"
)


profile, count = re.subn(
    r'\s*std::string\("Показывать FPS: "\)'
    r'\s*\+\s*yesNo\(settings\.showFPS\),',
    "",
    profile
)

assert count == 1, "FPS option not found"


profile, count = re.subn(
    r"for \(int i = 0; i < 6; i\+\+\)"
    r"(\s*\{\s*drawButton)",
    r"for (int i = 0; i < 5; i++)\1",
    profile
)

assert count == 1


# Add profile navigation hint.

profile = replace_once(
    profile,
    'drawHeader(scene, "Профиль");',
    '''drawHeader(scene, "Профиль");

        smallFont.draw(
            scene,
            "Triangle: раздел профиля",
            layout.contentX() + 450,
            85,
            muted,
            background,
            layout.contentWidth() - 450
        );'''
)


# Final safety checks.

assert "scene.SetActiveFrameBuffer(0);" in main
assert "scene.FrameBufferSwap();" in main
assert "scene.SubmitFlip(frame);" in main
assert "scene.FrameWait(frame);" in main

assert "settings.showFPS" not in main
assert "settings.showFPS" not in profile

assert "imageCache.setPerformanceMode" in main

assert main.rstrip().endswith("}")
assert profile.rstrip().endswith("}")


# Save corrected source files.

main_path.write_text(main, encoding="utf-8")
profile_path.write_text(profile, encoding="utf-8")


print("========== V0.6 FINALIZATION ==========")
print("OK: Main function restored")
print("OK: Header declarations")
print("OK: Performance mode")
print("OK: FPS option hidden")
print("OK: Profile navigation hint")
print("OK: Framebuffer fix preserved")
print("========== READY ==========")
