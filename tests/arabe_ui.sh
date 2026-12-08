#!/bin/bash
# Arabic joined-form regression.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-arabe-ui.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/arabe_ui.c src/bidi.c -Isrc -I/usr/include \
  -o "$work/test"
"$work/test"
