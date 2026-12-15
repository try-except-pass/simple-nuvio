#!/bin/bash
# The long run (Windows, Git Bash): quick suite, Windows build, then real
# playback with the signed-in account and live add-ons (tests/long.py). Plays
# land in the account's history. Close Nuvio first.
#   bash tests/long.sh [case ...]
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/run.sh
MSYS2_ARG_CONV_EXCL='*' MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc \
  'cd "$0" && bash tools/windows.sh --build --hooks' "$PWD"
PYTHONUTF8=1 exec /c/msys64/ucrt64/bin/python.exe tests/long.py "$@"
