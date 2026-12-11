#!/usr/bin/env bash

set -euo pipefail

mkdir -p vendor/stb

curl -fL --retry 3 \
  https://raw.githubusercontent.com/nothings/stb/master/stb_image.h \
  -o vendor/stb/stb_image.h

test -s vendor/stb/stb_image.h

echo "========== IMAGE DECODER READY =========="

ls -lh vendor/stb/
