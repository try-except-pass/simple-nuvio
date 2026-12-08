#!/bin/bash
# Runs a command on a copy of the working tree inside the Linux image, and copies
# build/testes back. A copy because tests on a Windows bind mount are very slow.
#   bash tools/docker/run.sh 'bash tools/testes.sh'
set -euo pipefail
cd "$(dirname "$0")/../.."
export MSYS_NO_PATHCONV=1
docker build -q -t nuvio-linux -f tools/docker/linux.Dockerfile tools/docker >/dev/null
mkdir -p build/testes
c=$(docker create -w /work nuvio-linux bash -c "mkdir -p build/testes; $1")
trap 'docker rm -f "$c" >/dev/null' EXIT
git ls-files -z -co --exclude-standard |
  { while IFS= read -r -d '' f; do [ -e "$f" ] && printf '%s\0' "$f"; done; } |
  tar --null -T - -cf - | docker cp - "$c:/work"
[ -f local.properties ] && docker cp local.properties "$c:/work/local.properties"
rc=0
docker start -a "$c" || rc=$?
docker cp "$c:/work/build/testes/." build/testes/ 2>/dev/null || true
exit $rc
