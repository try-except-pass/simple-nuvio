#!/bin/bash
# Featured deep picks (heroColher / cat_definir_reserva). See tests/destaque_sorteio.c.
#
#   bash tests/destaque_sorteio.sh
set -eu
cd "$(dirname "$0")/.."
read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
out=$(mktemp "${TMPDIR:-/tmp}/nuvio-destaque-sorteio.XXXXXX")
trap 'rm -f "$out"' EXIT
cc -std=gnu11 -Isrc -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
  -ffunction-sections -fdata-sections -Wl,--gc-sections -w "${sdk[@]}" \
  tests/destaque_sorteio.c src/catalogo.c src/js.c \
  $(pkg-config --libs sdl2) -pthread -lm -o "$out"
"$out"
