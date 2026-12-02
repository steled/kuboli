#!/usr/bin/env bash
# Fuzzes the save game parser (phase 7, ADR 0018) with libFuzzer in a pinned Ubuntu image, for
# hosts without clang. CI runs `make -C tests fuzz` directly.
#
#   tools/fuzz.sh [SECONDS]     default 600 (agreed local run, docs/STATUS.md)
set -euo pipefail

UBUNTU_IMAGE="ubuntu:24.04@sha256:562111b88caa79c71391c0c4d3c2114a7d5c35915c20561fd893cb1e07929e6b"
seconds="${1:-600}"
root="$(cd "$(dirname "$0")/.." && pwd)"

docker run --rm -v "$root:/src" -w /src "$UBUNTU_IMAGE" bash -euo pipefail -c "
  apt-get update -qq && apt-get install -y -qq --no-install-recommends clang libclang-rt-18-dev make >/dev/null
  clang --version | head -1
  make -C tests fuzz FUZZ_SECONDS=$seconds
  chown -R $(id -u):$(id -g) tests/build
"
