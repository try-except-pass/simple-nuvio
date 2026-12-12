#!/bin/bash
# The quick logic suite. Windows (Git Bash or MSYS2) and Linux.
#   bash tests/run.sh             # build what changed, run every area in parallel
#   bash tests/run.sh source ...  # only these areas
# Linux from Windows: bash tools/docker/run.sh 'bash tests/run.sh'
set -euo pipefail
cd "$(dirname "$0")/.."

case "$(uname -s)" in
  MINGW*|MSYS*)
    if ! command -v make >/dev/null || ! command -v gcc >/dev/null; then   # only in the MSYS2 UCRT64 shell
      MSYS2_ARG_CONV_EXCL='*' MSYSTEM=UCRT64 exec /c/msys64/usr/bin/bash.exe -lc \
        'cd "$0" && exec bash tests/run.sh "$@"' "$PWD" "$@"
    fi ;;
esac
exec make --no-print-directory -s -f tests/logic.mk -k -Otarget -j"$(nproc)" AREAS="$*"
