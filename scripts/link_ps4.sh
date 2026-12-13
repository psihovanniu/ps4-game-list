
#!/usr/bin/env bash

set -euo pipefail

SDK="${OO_PS4_TOOLCHAIN:?SDK not configured}"

TOOLS="$SDK/bin/linux"

COMMON="vendor/openorbis/samples/_common"

mkdir -p build

echo "========== CHECKING SDK LIBRARIES =========="

for LIB in \
  SceVideoOut \
  SceSysmodule \
  SceFreeType \
  ScePad \
  SceUserService \
  SceImeDialog
do

  if [ ! -f "$SDK/lib/lib${LIB}.a" ] && \
     [ ! -f "$SDK/lib/lib${LIB}.so" ]; then

    echo "ERROR: Missing SDK library: $LIB"
    exit 1

  fi

  echo "OK: $LIB"

done

echo "========== COMPILING COMPATIBILITY MODULE =========="

clang++ \
  --target=x86_64-pc-freebsd12-elf \
  --sysroot="$SDK" \
  -isystem "$SDK/include" \
  -isystem "$SDK/include/c++/v1" \
  -I "$COMMON" \
  -I src \
  -std=gnu++17 \
  -D_GNU_SOURCE \
  -D_DEFAULT_SOURCE \
  -DGRAPHICS_USES_FONT \
  -O2 \
  -fPIC \
  -funwind-tables \
  -c src/compat.cpp \
  -o build/compat.o

test -s build/compat.o

echo "========== LINKING PS4 LIBRARY V0.6 =========="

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
  build/compat.o \
  -lc \
  -lkernel \
  -lc++ \
  -lSceVideoOut \
  -lSceSysmodule \
  -lSceFreeType \
  -lScePad \
  -lSceUserService \
  -lSceImeDialog \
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
