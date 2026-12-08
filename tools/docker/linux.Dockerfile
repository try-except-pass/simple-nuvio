# Linux desktop preview and test suite, for hosts without Linux (see tools/docker/run.sh).
FROM rust:1.88-slim-bookworm AS rust

FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential clang ccache pkg-config python3 git ca-certificates curl file jq ripgrep \
    ffmpeg libavformat-dev libavcodec-dev libavutil-dev libswresample-dev imagemagick \
    libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libgles-dev libegl-dev zlib1g-dev
COPY --from=rust /usr/local/cargo /usr/local/cargo
COPY --from=rust /usr/local/rustup /usr/local/rustup
COPY cc-split.sh /usr/local/bin/cc
RUN chmod +x /usr/local/bin/cc && cp /usr/local/bin/cc /usr/local/bin/gcc \
  && mkdir -p -m 700 /tmp/xdg
ENV PATH=/usr/local/cargo/bin:$PATH RUSTUP_HOME=/usr/local/rustup CARGO_HOME=/usr/local/cargo \
    XDG_RUNTIME_DIR=/tmp/xdg CCACHE_DIR=/ccache CCACHE_MAXSIZE=20G CCACHE_NOHASHDIR=1
