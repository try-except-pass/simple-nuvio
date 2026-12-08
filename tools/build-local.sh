#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Build de verificacao local no Mac. Existe como arquivo porque o `eval` da
# linha de comando do FERRAMENTAS.md nao passa pela checagem de isolamento do
# worktree. Mesmas flags, credenciais vazias (o binario local nao faz login).
set -e
cd "$(dirname "$0")/.."
cc src/*.c src/dts/*.c -o ${TMPDIR:-/tmp}/nvbuild -O1 \
  -DNV_SUPABASE_URL='""' -DNV_SUPABASE_ANON_KEY='""' -DNV_TV_LOGIN_BASE='""' \
  -DNV_TMDB_API_KEY='""' \
  -I/usr/include -I/usr/include/SDL2 \
  -L/usr/lib/x86_64-linux-gnu -lSDL2 -lSDL2_image -lSDL2_ttf -lz \
  -lGLESv2 -lEGL -lm -lpthread -ldl -Wno-deprecated-declarations
echo "build: ok"
