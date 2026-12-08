#!/bin/bash
# #200: the addon item's poster is the one at the ROOT of the meta, not the
# nested `_providerArt` AIOMetadata sends first (tests/posteraddon.c includes
# descoberta.c).
set -eu
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
cd "$(dirname "$0")/.."
cc src/catalogo.c src/cwordem.c tests/posteraddon.c src/cotacat.c \
  src/js.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/artefontes.c \
  -Isrc -Itests -I/usr/include -I/usr/include/SDL2 \
  -o ${TMPDIR}/nuvio-posteraddon-tests -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR}/nuvio-posteraddon-tests
