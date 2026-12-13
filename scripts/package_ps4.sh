#!/usr/bin/env bash

set -euo pipefail

SDK="${OO_PS4_TOOLCHAIN:?SDK not configured}"
TOOLS="$SDK/bin/linux"

ROOT="$(pwd)"

TITLE="PS4 Library"
VERSION="01.10"
TITLE_ID="BREW02000"
CONTENT_ID="IV0000-BREW02000_00-PS4LIBRARY000000"

export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1

echo "========== PREPARING PACKAGE =========="

mkdir -p package/sce_sys/about
mkdir -p package/sce_module
mkdir -p package/assets/fonts
mkdir -p package/assets/avatars
mkdir -p package/assets/trophies
mkdir -p dist

test -s build/eboot.bin
test -s games.json

cp build/eboot.bin package/
cp games.json package/

if [ -d covers ]; then
  cp -r covers package/
fi

if [ -d images ]; then
  cp -r images package/
fi

cp assets/fonts/*.ttf package/assets/fonts/
cp assets/fonts/OFL.txt package/assets/fonts/ 2>/dev/null || true

if [ -d assets/avatars ]; then
  cp -r assets/avatars/* package/assets/avatars/ 2>/dev/null || true
fi

if [ -d assets/trophies ]; then
  cp -r assets/trophies/* package/assets/trophies/ 2>/dev/null || true
fi

RIGHT=$(find "$SDK" vendor/openorbis \
  -type f -name right.sprx \
  -print -quit)

test -n "$RIGHT"

cp "$RIGHT" package/sce_sys/about/right.sprx

echo "========== COPYING SYSTEM MODULES =========="

for MOD in libc.prx libSceFios2.prx; do

  SRC="$SDK/samples/hello_world/sce_module/$MOD"

  if [ ! -s "$SRC" ]; then
    SRC=$(find "$SDK" vendor/openorbis \
      -type f -name "$MOD" \
      -print -quit)
  fi

  test -n "$SRC"
  test -s "$SRC"

  cp "$SRC" "package/sce_module/$MOD"

  echo "OK: $MOD from $SRC"
done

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

echo "========== CREATING GP4 (Python) =========="

python3 - <<'PY'
import os
import xml.etree.ElementTree as ET
from pathlib import Path, PurePosixPath

CONTENT_ID = "IV0000-BREW02000_00-PS4LIBRARY000000"

root = ET.Element("psproject", {
    "fmt": "gp4",
    "version": "1000"
})

volume = ET.SubElement(root, "volume")
ET.SubElement(volume, "volume_type").text = "pkg_ps4_app"
volume_id = ET.SubElement(volume, "volume_id")
volume_id.text = "PS4LIBRARY"
volume_ts = ET.SubElement(volume, "volume_ts")
from datetime import datetime, timezone
volume_ts.text = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M:%S")

package = ET.SubElement(volume, "package", {
    "content_id": CONTENT_ID,
    "passcode": "00000000000000000000000000000000",
    "storage_type": "digital50",
    "app_type": "full"
})

files_el = ET.SubElement(root, "files")
rootdir = ET.SubElement(root, "rootdir")

# Collect all files
all_files = []
for dirpath, dirnames, filenames in os.walk("."):
    for name in filenames:
        full = os.path.join(dirpath, name)
        rel = os.path.relpath(full, ".").replace("\\", "/")
        if rel.startswith("./"):
            rel = rel[2:]
        all_files.append(rel)

all_files.sort()

print("Total files:", len(all_files))

# Required files check
required = [
    "eboot.bin",
    "games.json",
    "sce_sys/param.sfo",
    "sce_sys/icon0.png",
    "sce_sys/about/right.sprx",
    "sce_module/libc.prx",
    "sce_module/libSceFios2.prx",
]

for path in required:
    assert path in all_files, f"Missing required file: {path}"
    print("OK:", path)

covers = sum(1 for p in all_files if p.startswith("covers/") and p.endswith(".jpg"))
images = sum(1 for p in all_files if p.startswith("images/") and p.endswith(".jpg"))

print("Covers:", covers)
print("Backgrounds:", images)

assert covers >= 2000, f"Too few covers: {covers}"

# Build directory tree
dirs = set()
for path in all_files:
    parent = PurePosixPath(path).parent
    while str(parent) != ".":
        dirs.add(str(parent))
        parent = parent.parent

nodes = {".": rootdir}

for directory in sorted(dirs, key=lambda p: (p.count("/"), p)):
    path = PurePosixPath(directory)
    parent = str(path.parent)
    node = ET.SubElement(nodes[parent], "dir", {"targ_name": path.name})
    nodes[directory] = node

# Add files
for rel in all_files:
    ET.SubElement(files_el, "file", {
        "targ_path": rel,
        "orig_path": rel
    })

tree = ET.ElementTree(root)
ET.indent(tree, space="  ")
tree.write("pkg.gp4", encoding="utf-8", xml_declaration=True)

print("========== GP4 CREATED ==========")
PY

test -s pkg.gp4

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
