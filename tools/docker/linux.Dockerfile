# Linux desktop preview and test suite, for hosts without Linux (see tools/docker/run.sh).
FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential clang pkg-config python3 git ca-certificates curl file jq \
    libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libgles-dev libegl-dev zlib1g-dev
