#!/usr/bin/env bash

set -euo pipefail

REPO="https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain.git"

mkdir -p vendor

if [ ! -d vendor/openorbis ]; then
    git clone --depth 1 "$REPO" vendor/openorbis
fi

COMMON="vendor/openorbis/samples/_common"

test -f "$COMMON/graphics.h"
test -f "$COMMON/log.h"

echo "========== GRAPHICS =========="

find "$COMMON" -maxdepth 2 -type f

echo "========== INPUT =========="

find vendor/openorbis/samples/input \
    -name '*.cpp' -o -name '*.h'

echo "========== READY =========="
