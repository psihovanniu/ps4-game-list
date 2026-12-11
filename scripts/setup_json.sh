#!/usr/bin/env bash

set -euo pipefail

mkdir -p vendor/json

echo "Downloading JSON library..."

curl -fL --retry 3 \
  https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp \
  -o vendor/json/json.hpp

curl -fL --retry 3 \
  https://raw.githubusercontent.com/nlohmann/json/v3.11.3/LICENSE.MIT \
  -o vendor/json/LICENSE.MIT

test -s vendor/json/json.hpp

echo "========== JSON LIBRARY READY =========="

ls -lh vendor/json/
