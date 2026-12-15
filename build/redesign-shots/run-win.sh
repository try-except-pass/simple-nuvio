#!/bin/bash
# Native Windows version of run.sh (GPU, no Docker). Run inside MSYS2 UCRT64, from the repo root.
# ONLY=<name> one program (default removeguide). Output build/redesign-shots/<OUT:-name>/
set -euo pipefail
cd "$(dirname "$0")/../.."
n=${ONLY:-removeguide}; OUT=build/redesign-shots/${OUT:-$n}
DEPS=(sdl2 SDL2_image SDL2_ttf zlib mpv)
ENVF=$(mktemp); trap 'rm -f "$ENVF"' EXIT; bash tools/env.sh --env-file "$ENVF"
DEF=(-DNV_WINDOWS -D_POSIX_THREAD_SAFE_FUNCTIONS -D_FILE_OFFSET_BITS=64 -D_CRT_RAND_S -DNV_SHOT_HOOKS)
while IFS='=' read -r k v; do v=${v//\/\\}; v=${v//\"/\\\"}; DEF+=("-D$k=\"$v\""); done < "$ENVF"
read -r -a CF <<< "$(pkg-config --cflags "${DEPS[@]}")"; read -r -a LB <<< "$(pkg-config --libs "${DEPS[@]}")"
F=(-std=gnu17 -Isrc -isystem src/win/posix -include src/win/compat.h -O1 -w "${DEF[@]}" "${CF[@]}")
O=build/redesign-shots/obj-win; [ "$n" = removeguide ] || O=$O-$n; mkdir -p $O
[ "$n" = settings ] && F+=(-DAJUSTES_TESTE -include build/redesign-shots/ajt.h)   # its own object folder: ajustes.c with the test doors
for s in src/*.c src/dts/*.c src/win/*.c; do [ "$s" = src/main.c ] || echo "$s"; done |
  xargs -P"$(nproc)" -I{} sh -c 'o='$O'/$(echo {} | tr / _).o; [ $o -nt {} ] || gcc '"${F[*]@Q}"' -c {} -o $o || echo FAILED {}'
gcc "${F[@]}" -Itests -include build/redesign-shots/rgb.h build/redesign-shots/old/${n}_shot.c $(ls $O/*.o | grep -v "${EXCLUDE:-^$}") -o $O/$n.exe "${LB[@]}" -lGLESv2 -lEGL -lws2_32 -ladvapi32 -pthread -lm -Wl,--stack,8388608
D=$(mktemp -d); [ -d build/redesign-shots/old/user ] && cp build/redesign-shots/old/user/* $D/
rm -rf "$OUT"; mkdir -p "$OUT"; cp -u build/windows/*.dll $O/ 2>/dev/null || true
ANGLE_DEFAULT_PLATFORM=gl WALK_ONLY="${WALK_ONLY:-}" NUVIO_DADOS=$D NUVIO_TESTE_DIR=$D $O/$n.exe "$OUT/$n"
