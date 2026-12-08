#!/bin/bash
# Every spot the release bump touches says the same version (default 2.0.8).
#   bash tests/versao_208.sh [version]
set -u
cd "$(dirname "$0")/.."
v=${1:-2.0.8}
rc=0
chk() { grep -q -- "$2" "$1" && echo "PASS: $1" || { echo "FAIL: $1 lacks $2"; rc=1; }; }
chk deploy/app/appinfo.json "\"version\": \"$v\""
exit $rc
