#!/bin/bash
# Reproducoes da revisao: corte apos conclusao e fallback ON -> OFF.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cwleg.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-Isrc -I/usr/include -I/usr/include/SDL2 -O1 -g
       -Wno-macro-redefined -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc src/catalogo.c src/progresso.c src/cwordem.c src/cwretido.c tests/cwleg_fallback.c \
    src/cotacat.c src/js.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c \
    "${flags[@]}" -o "$work/fallback"
"$work/fallback"
