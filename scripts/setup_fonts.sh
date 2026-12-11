#!/usr/bin/env bash

set -euo pipefail

mkdir -p assets/fonts

BASE="https://raw.githubusercontent.com/google/fonts/main/ofl/montserrat"

echo "Downloading Montserrat..."

curl -fL --retry 3 \
  "$BASE/Montserrat%5Bwght%5D.ttf" \
  -o /tmp/Montserrat.ttf

python3 -m pip install fonttools

python3 -m fontTools.varLib.instancer \
  /tmp/Montserrat.ttf wght=400 \
  -o assets/fonts/Montserrat-Regular.ttf

python3 -m fontTools.varLib.instancer \
  /tmp/Montserrat.ttf wght=600 \
  -o assets/fonts/Montserrat-SemiBold.ttf

curl -fL --retry 3 \
  "$BASE/OFL.txt" \
  -o assets/fonts/OFL.txt

python3 - <<'PY'
from fontTools.ttLib import TTFont

for name in ["Regular", "SemiBold"]:
    path = f"assets/fonts/Montserrat-{name}.ttf"
    font = TTFont(path)
    cmap = font.getBestCmap()

    for char in "ГлавнаяКаталогБиблиотекаПрофильЁё…":
        assert ord(char) in cmap, f"Missing: {char}"

    print(f"OK: {name}, Cyrillic supported")
PY

echo "========== FONTS READY =========="

ls -lh assets/fonts/
