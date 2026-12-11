
#!/usr/bin/env bash

set -euo pipefail

SDK="${OO_PS4_TOOLCHAIN:?SDK not configured}"
TOOLS="$SDK/bin/linux"

ROOT="$(pwd)"

TITLE="PS4 Library"
VERSION="01.00"
TITLE_ID="BREW02000"
CONTENT_ID="IV0000-BREW02000_00-PS4LIBRARY000000"

export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1

echo "========== PREPARING PACKAGE =========="

mkdir -p package/sce_sys/about
mkdir -p package/assets/fonts
mkdir -p dist

test -s build/eboot.bin
test -s games.json

cp build/eboot.bin package/
cp games.json package/

cp -r covers package/
cp -r images package/

cp assets/fonts/*.ttf package/assets/fonts/
cp assets/fonts/OFL.txt package/assets/fonts/

RIGHT=$(find "$SDK" vendor/openorbis \
  -type f -name right.sprx \
  -print -quit)

if [ -z "$RIGHT" ]; then
  echo "ERROR: right.sprx not found"
  exit 1
fi

cp "$RIGHT" package/sce_sys/about/right.sprx

echo "========== CREATING ICON =========="

python3 - <<'PY'
from PIL import Image, ImageDraw

img = Image.new("RGB", (512, 512), (16, 16, 24))
draw = ImageDraw.Draw(img)

for x in [80, 204, 328]:
    draw.rounded_rectangle(
        (x, 135, x + 104, 345),
        radius=14,
        fill=(112, 69, 212),
        outline=(167, 139, 250),
        width=4
    )

draw.rectangle(
    (80, 375, 432, 389),
    fill=(167, 139, 250)
)

img.save("package/sce_sys/icon0.png")
PY

cd package

PKG="$TOOLS/PkgTool.Core"
SFO="sce_sys/param.sfo"

echo "========== CREATING PARAM.SFO =========="

"$PKG" sfo_new "$SFO"

"$PKG" sfo_setentry "$SFO" APP_TYPE \
  --type Integer --maxsize 4 --value 1

"$PKG" sfo_setentry "$SFO" APP_VER \
  --type Utf8 --maxsize 8 --value "$VERSION"

"$PKG" sfo_setentry "$SFO" ATTRIBUTE \
  --type Integer --maxsize 4 --value 0

"$PKG" sfo_setentry "$SFO" CATEGORY \
  --type Utf8 --maxsize 4 --value gd

"$PKG" sfo_setentry "$SFO" CONTENT_ID \
  --type Utf8 --maxsize 48 --value "$CONTENT_ID"

"$PKG" sfo_setentry "$SFO" DOWNLOAD_DATA_SIZE \
  --type Integer --maxsize 4 --value 0

"$PKG" sfo_setentry "$SFO" SYSTEM_VER \
  --type Integer --maxsize 4 --value 0

"$PKG" sfo_setentry "$SFO" TITLE \
  --type Utf8 --maxsize 128 --value "$TITLE"

"$PKG" sfo_setentry "$SFO" TITLE_ID \
  --type Utf8 --maxsize 12 --value "$TITLE_ID"

"$PKG" sfo_setentry "$SFO" VERSION \
  --type Utf8 --maxsize 8 --value "$VERSION"

test -s "$SFO"

echo "========== CREATING GP4 =========="

mapfile -t FILES < <(
  find eboot.bin games.json \
    sce_sys assets covers images \
    -type f \
    ! -name cover_sources.json \
    | sort
)

echo "Files to package: ${#FILES[@]}"

"$TOOLS/create-gp4" \
  -out pkg.gp4 \
  --content-id="$CONTENT_ID" \
  --files "${FILES[*]}"

test -s pkg.gp4

echo "========== VERIFYING GP4 =========="

python3 - <<'PY'
import xml.etree.ElementTree as ET

root = ET.parse("pkg.gp4").getroot()

files = root.findall(".//file")

paths = {
    f.get("targ_path", "").replace("\\", "/")
    for f in files
}

print("GP4 files:", len(files))

required = [
    "eboot.bin",
    "games.json",
    "sce_sys/param.sfo",
    "sce_sys/icon0.png",
    "sce_sys/about/right.sprx",
    "assets/fonts/Montserrat-Regular.ttf",
    "assets/fonts/Montserrat-SemiBold.ttf"
]

for path in required:
    if path not in paths:
        raise SystemExit(
            "ERROR: Missing GP4 entry: " + path
        )

    print("OK:", path)

covers = sum(
    p.startswith("covers/") and p.endswith(".jpg")
    for p in paths
)

images = sum(
    p.startswith("images/") and p.endswith(".jpg")
    for p in paths
)

print("Covers:", covers)
print("Backgrounds:", images)

assert covers == 2000, "Incorrect cover count"
assert images == 1999, "Incorrect background count"

print("========== GP4 VERIFIED ==========")
PY

echo "========== BUILDING PKG =========="

"$PKG" pkg_build pkg.gp4 "$ROOT/dist"

cd "$ROOT"

RESULT=$(find dist -name '*.pkg' -print -quit)

test -n "$RESULT"
test -s "$RESULT"

echo "========== PKG READY =========="

ls -lh dist/

sha256sum "$RESULT" > dist/SHA256SUMS.txt

echo "========== BUILD COMPLETE =========="
