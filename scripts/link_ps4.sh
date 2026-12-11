
#!/usr/bin/env bash

set -euo pipefail

SDK="${OO_PS4_TOOLCHAIN:?SDK not configured}"

TOOLS="$SDK/bin/linux"

mkdir -p build

echo "========== LINKING PS4 LIBRARY =========="

ld.lld \
  -m elf_x86_64 \
  -pie \
  --script "$SDK/link.x" \
  --eh-frame-hdr \
  -L"$SDK/lib" \
  build/main.o \
  build/graphics.o \
  build/controller.o \
  build/image_decoder.o \
  -lc \
  -lkernel \
  -lc++ \
  -lSceVideoOut \
  -lSceSysmodule \
  -lSceFreeType \
  -lScePad \
  -lSceUserService \
  "$SDK/lib/crt1.o" \
  -o build/ps4-library.elf

test -s build/ps4-library.elf

echo "========== ELF READY =========="

export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1

"$TOOLS/create-fself" \
  -in=build/ps4-library.elf \
  -out=build/ps4-library.oelf \
  --eboot "build/eboot.bin" \
  --paid 0x3800000000000011

test -s build/eboot.bin

echo "========== EBOOT READY =========="

ls -lh build/
