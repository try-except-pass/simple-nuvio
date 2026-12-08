#!/bin/bash
# Installed as cc/gcc in the test image. Most tests hand the whole app to one compiler call,
# which nothing can cache: compile each .c through ccache, then link the objects.
real=/usr/bin/$(basename "$0")
nsrc=0
for a in "$@"; do
  case "$a" in
    -c|-E|-S|-x|-M|-MM) exec ccache "$real" "$@";;
    *.c) nsrc=$((nsrc+1));;
  esac
done
[ "$nsrc" -lt 2 ] && exec "$real" "$@"
cflags=(); prev=
for a in "$@"; do
  if [ "$prev" = -o ]; then prev=; continue; fi
  case "$a" in
    -o) prev=-o;;
    *.c|*.o|*.a|*.so|-l*|-L*|-Wl,*) ;;
    *) cflags+=("$a");;
  esac
done
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
args=(); n=0
for a in "$@"; do
  case "$a" in
    *.c) n=$((n+1)); ccache "$real" "${cflags[@]}" -c "$a" -o "$tmp/$n.o" || exit; args+=("$tmp/$n.o");;
    *) args+=("$a");;
  esac
done
"$real" "${args[@]}"
