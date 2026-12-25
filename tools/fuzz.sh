#!/usr/bin/env bash
# Fuzzes the save game parser (phase 7, ADR 0018) with libFuzzer in a pinned Ubuntu image, for
# hosts without clang. CI runs `make -C tests fuzz` directly.
#
#   tools/fuzz.sh [SECONDS]     default 600 (agreed local run, docs/STATUS.md)
set -euo pipefail

UBUNTU_IMAGE="ubuntu:24.04@sha256:541f4bc68ba6724c7bbf055e3f8e9fd1be134f690a5521a22e7904249ed82f09"
seconds="${1:-600}"
root="$(cd "$(dirname "$0")/.." && pwd)"

docker run --rm -v "$root:/src" -w /src "$UBUNTU_IMAGE" bash -euo pipefail -c "
  apt-get update -qq && apt-get install -y -qq --no-install-recommends clang libclang-rt-18-dev make >/dev/null
  clang --version | head -1
  make -C tests fuzz FUZZ_SECONDS=$seconds
  chown -R $(id -u):$(id -g) tests/build
"
