#!/bin/bash
# Native Windows 11 build (MSYS2 UCRT64 shell). Video plays through libmpv.
#   bash tools/windows.sh           # build and run
#   bash tools/windows.sh --build   # build only
#   bash tools/windows.sh --preview # browse UI without an account (test build)
#   bash tools/windows.sh --hooks   # test build: /tmp doors (key, video, shot). Output build/windows-test
#   bash tools/windows.sh --check   # self-check of src/win/compat.c
#   bash tools/windows.sh --video-test   # playback self-test (needs ffmpeg, mkvtoolnix-cli, python)
# build/windows/ is self-contained: Nuvio.exe, DLLs and assets (double-click it).
set -euo pipefail
cd "$(dirname "$0")/.."

if [ "${1:-}" = --check ]; then   # self-check of the POSIX shim
  mkdir -p build/windows/check
  gcc -std=gnu17 -D_CRT_RAND_S -isystem src/win/posix -include src/win/compat.h \
    tests/windows_compat.c src/win/compat.c -o build/windows/check/check.exe -lws2_32 -ladvapi32
  cd build/windows/check && exec ./check.exe
fi

BUILD_ONLY=0
VIDEO_TEST=0
HOOKS=0   # NUVIO_TEST_HOOKS: the /tmp key/video/shot doors; never in the release build
while [ "$#" -gt 0 ]; do
  case "$1" in
    --build) BUILD_ONLY=1; shift ;;
    --video-test) BUILD_ONLY=1; VIDEO_TEST=1; HOOKS=1; shift ;;
    --preview) export NUVIO_UI_PREVIEW=1; HOOKS=1; shift ;;
    --hooks) HOOKS=1; shift ;;
    *) break ;;
  esac
done
CC="${CC:-gcc}"
DEPS=(sdl2 SDL2_image SDL2_ttf zlib mpv)
if ! pkg-config --exists "${DEPS[@]}" || [ ! -f /ucrt64/lib/libGLESv2.dll.a ]; then
  echo "windows.sh: in MSYS2 UCRT64 install mingw-w64-ucrt-x86_64-{gcc,pkgconf,SDL2,SDL2_image,SDL2_ttf,angleproject,zlib,mpv,curl,libwebp}." >&2
  exit 2
fi

ENVF=$(mktemp)
trap 'rm -f "$ENVF"' EXIT
bash tools/env.sh --env-file "$ENVF"
DEFINES=(-DNV_WINDOWS -D_POSIX_THREAD_SAFE_FUNCTIONS -D_FILE_OFFSET_BITS=64 -D_CRT_RAND_S)
[ "$HOOKS" = 0 ] || DEFINES+=(-DNUVIO_TEST_HOOKS)
while IFS='=' read -r name value; do
  # Pass each definition as one argument, including literal C string quotes.
  value=${value//\\/\\\\}
  value=${value//\"/\\\"}
  DEFINES+=("-D$name=\"$value\"")
done < "$ENVF"
read -r -a DEP_CFLAGS <<< "$(pkg-config --cflags "${DEPS[@]}")"
read -r -a DEP_LIBS <<< "$(pkg-config --libs "${DEPS[@]}")"
OUT=build/windows
# The test builds apart: Windows cannot replace an exe that is running.
[ "$HOOKS" = 0 ] || OUT=build/windows-test
mkdir -p "$OUT"
windres src/win/nuvio.rc "$OUT/manifest.o"
FLAGS=(-std=gnu17 -Isrc -isystem src/win/posix -include src/win/compat.h -O2 -g "${DEFINES[@]}" "${DEP_CFLAGS[@]}")
LIBS=("${DEP_LIBS[@]}" -lGLESv2 -lEGL -lws2_32 -ladvapi32 -pthread -lm -Wl,--stack,8388608)
# gnu17: the shared code uses ATOMIC_VAR_INIT, gone from gcc's C23 default.
# 8 MB stack like Linux: some screens keep large buffers on it.
"$CC" src/*.c src/dts/*.c src/win/*.c "$OUT/manifest.o" "${FLAGS[@]}" -o "$OUT/Nuvio.exe" "${LIBS[@]}"
rm -f "$OUT/manifest.o"

# DLLs: what the exe links, plus the ones only loaded at run time (SDL2 is sdl2-compat over SDL3, EGL; rede.c; webp.c).
RUNTIME=(/ucrt64/bin/SDL3.dll /ucrt64/bin/libEGL.dll /ucrt64/bin/libcurl-4.dll /ucrt64/bin/libwebp-7.dll)
ldd "$OUT/Nuvio.exe" "${RUNTIME[@]}" | awk '$3 ~ /^\/ucrt64\// { print $3 }' | sort -u |
  while read -r dll; do cp -u "$dll" "$OUT/"; done
cp -u "${RUNTIME[@]}" "$OUT/"
rm -rf "$OUT/art" "$OUT/fonts" "$OUT/licencas"
cp -r deploy/app/art deploy/app/fonts deploy/app/licencas "$OUT/"
# Strip personal/token files from the copy, with the same lists as the TV package (tools/arm.sh).
eval "$(sed -n '/^ARQ_DE_PESSOA=/,/"$/p;/^GLOB_DE_PESSOA=/p;/^ACERVO_DE_PESSOA=/p;/^DIR_DE_PESSOA=/p' tools/arm.sh)"
[ -n "${ARQ_DE_PESSOA:-}" ] && [ -n "${GLOB_DE_PESSOA:-}" ] || { echo "windows.sh: cannot read the personal-file lists from tools/arm.sh" >&2; exit 3; }
rm -rf "$OUT/art/cache"
for f in $ARQ_DE_PESSOA $ACERVO_DE_PESSOA; do rm -f "$OUT/art/$f"; done
for g in $GLOB_DE_PESSOA; do rm -f "$OUT"/art/$g; done
for d in $DIR_DE_PESSOA; do rm -rf "$OUT/art/$d"; done
echo "Windows build: $PWD/$OUT/Nuvio.exe"
if [ "$VIDEO_TEST" = 1 ]; then exec bash tests/windows_video.run "$CC" "$OUT" "${FLAGS[@]}" -- "${LIBS[@]}"; fi
if [ "$BUILD_ONLY" = 1 ]; then exit 0; fi

rm -f "$ENVF"
trap - EXIT
# Data and log: %LOCALAPPDATA%\Nuvio (-preview), or NUVIO_DADOS.
exec "$OUT/Nuvio.exe" "$@"
