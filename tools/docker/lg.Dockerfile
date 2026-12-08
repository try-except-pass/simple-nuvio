# tools/Dockerfile (LG toolchain, built as nuvio-webos-sdk) plus ares-package for the .ipk.
FROM nuvio-webos-sdk
RUN apt-get update && apt-get install -y --no-install-recommends nodejs npm git binutils \
  && npm install -g @webos-tools/cli && rm -rf /var/lib/apt/lists/*
