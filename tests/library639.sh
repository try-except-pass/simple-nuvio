#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
bash tests/contaoffline_limites.sh
bash tests/contapend.sh
bash tests/contalib.sh
