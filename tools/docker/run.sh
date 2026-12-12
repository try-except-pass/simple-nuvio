#!/bin/bash
# Runs a command on a copy of the tree inside the Linux image, and copies build/testes
# back. A copy because tests on a Windows bind mount are very slow.
#   bash tools/docker/run.sh 'bash tools/testes.sh'
#   NV_REF=<commit> bash tools/docker/run.sh ...    # that commit instead of the working tree
set -euo pipefail
cd "$(dirname "$0")/../.."
export MSYS_NO_PATHCONV=1
. tools/ctr.sh
ctr_build -q -t nuvio-linux -f tools/docker/linux.Dockerfile tools/docker >/dev/null
mkdir -p build/testes
# build/test lives on a volume, so the logic suite only recompiles what changed.
c=$(docker create -w /work -v nuvio-ccache:/ccache -v nuvio-testobj:/work/build/test nuvio-linux \
      bash -c "mkdir -p build/testes; git init -q . && git add -A >/dev/null 2>&1; $1")
trap 'docker rm -f "$c" >/dev/null' EXIT
if [ -n "${NV_REF:-}" ]; then
  git -c core.autocrlf=false archive "$NV_REF" | docker cp - "$c:/work"
else
  git ls-files -z -co --exclude-standard |
    { while IFS= read -r -d '' f; do [ -e "$f" ] && printf '%s\0' "$f"; done; } |
    tar --null -T - -cf - | docker cp - "$c:/work"
fi
[ -f local.properties ] && docker cp local.properties "$c:/work/local.properties"
rc=0
docker start -a "$c" || rc=$?
docker cp "$c:/work/build/testes/." build/testes/ 2>/dev/null || true
exit $rc
