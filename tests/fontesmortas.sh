#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontesmortas.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -pthread -I/usr/include -I/usr/include/SDL2
       -Wall -Wextra -ffunction-sections -fdata-sections -ffunction-sections -fdata-sections -Wl,--gc-sections)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/fontesmortas.c src/fontesmortas.c src/fontefalha.c src/fontefiltro.c src/linguas.c -o "$dir/teste"
if [ "$#" -gt 0 ]; then "$dir/teste" "$@"; else
  "$dir/teste"
  for caso in concorrencia ordem identidade; do "$dir/teste" "$caso"; done
fi
