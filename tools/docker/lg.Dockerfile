# tools/Dockerfile (LG toolchain, built as nuvio-webos-sdk) plus ares-package for the .ipk.
FROM node:22-bookworm-slim AS node

FROM nuvio-webos-sdk
# ares-package needs Node >= 20; bookworm ships 18.
COPY --from=node /usr/local/bin/node /usr/local/bin/node
COPY --from=node /usr/local/lib/node_modules /usr/local/lib/node_modules
RUN ln -s ../lib/node_modules/npm/bin/npm-cli.js /usr/local/bin/npm \
  && apt-get update && apt-get install -y --no-install-recommends git binutils \
  && npm install -g @webos-tools/cli && rm -rf /var/lib/apt/lists/*
