#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

# Focused syntax gate for the surfaces in this change; no link or full app build.
cc -fsyntax-only src/streams.c \
  -Isrc -I/usr/include -I/usr/include/SDL2 \
  -Wno-deprecated-declarations -Wno-macro-redefined

# Both Guide drawers use the configured Glass leaf and retain an opaque path.

# The Sources sheet uses adjustable opacity/Frost in Glass mode and the shared
# opaque material when Glass is off.
rg -q 'gfx_vidro_folha\(corpo,FOLHA_RAIO_IL/corpo.h,anim\)' src/streams.c
rg -q 'else plrui_material\(corpo,FOLHA_RAIO_IL,0,anim\)' src/streams.c

# The row style/order menu uses the shared Glass leaf (follows glass opacity),
# with no opaque base under it; the solid island stays for Glass off.
rg -q '^    gfx_vidro_folha\(m, 30\.0f / m\.h, a\);' src/ctxmenu.c
rg -q '^  \} else ilhaCtx\(m, 30\.0f, a\);' src/ctxmenu.c

echo 'glass surface contract: PASS'
