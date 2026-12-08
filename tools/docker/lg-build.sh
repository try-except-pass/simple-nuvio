#!/bin/bash
# Builds the LG .ipk in Docker on a PC; the package lands in build/ipk/.
#   bash tools/docker/lg-build.sh
# First run builds the toolchain image (long: libass and FFmpeg from source).
set -euo pipefail
cd "$(dirname "$0")/../.."
export MSYS_NO_PATHCONV=1
SDK_URL=https://github.com/openlgtv/buildroot-nc4/releases/download/webos-a38c582/arm-webos-linux-gnueabi_sdk-buildroot-x86_64.tar.gz
docker build --platform linux/amd64 --build-arg SDK_URL="$SDK_URL" -t nuvio-webos-sdk tools/
docker build --platform linux/amd64 -t nuvio-lg -f tools/docker/lg.Dockerfile tools/docker
c=$(docker create -w /work nuvio-lg bash -c '
  set -e
  export NUVIO_BUILD_JOBS=$(nproc) NUVIO_P2P_MOTOR=none NUVIO_ARES_PACKAGE=$(command -v ares-package)
  export NUVIO_RELEASE_OUT=/work/build/ipk ARM_BODY=/work/tools/lg-host/arm-body.sh
  export RUSTUP_HOME=/root/.rustup CARGO_HOME=/root/.cargo
  export NUVIO_DTS_CC=arm-webos-linux-gnueabi-gcc NUVIO_DTS_CXX=arm-webos-linux-gnueabi-g++
  bash tools/arm-host.sh --ipk --build')
trap 'docker rm -f "$c" >/dev/null' EXIT
git ls-files -z -co --exclude-standard |
  { while IFS= read -r -d '' f; do [ -e "$f" ] && printf '%s\0' "$f"; done; } |
  tar --null -T - -cf - | docker cp - "$c:/work"
[ -f local.properties ] && docker cp local.properties "$c:/work/local.properties"
docker start -a "$c"
mkdir -p build/ipk
docker cp "$c:/work/build/ipk/." build/ipk/
ls -l build/ipk
