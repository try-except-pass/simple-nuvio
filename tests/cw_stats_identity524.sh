#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cw-stats524.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -Wall -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function
  -Isrc -I/usr/include -I/usr/include/SDL2)
cc "${flags[@]}" src/catalogo.c src/progresso.c src/cwordem.c tests/cw_stats_identity524.c \
  src/cotacat.c src/js.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c \
  -ffunction-sections -fdata-sections -Wl,--gc-sections -o "$work/cw"
"$work/cw"
"$work/stats"
