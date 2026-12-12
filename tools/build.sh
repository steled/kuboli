#!/usr/bin/env bash
# Builds the firmware in the pinned ESP-IDF container and runs size report, network gate and SBOM.
# Same command locally and in CI. Requires Docker.
#   tools/build.sh         the normal build (firmware/build), as on a child's device
#   tools/build.sh --dev   a developer build (firmware/build-dev) with the USB commands for
#                          measurements and tests (CHARGE, MEASURE, ...; docs/power.md)
#   tools/build.sh --voice the voice trial (firmware/build-voice, ADR 0029): the developer build
#                          with the microphone on, for device 2 only
set -euo pipefail
cd "$(dirname "$0")/.."
# shellcheck source=tools/idf-image.env
source tools/idf-image.env
docker run --rm \
    -v "$PWD":/work -w /work \
    -e IDF_TARGET=esp32s3 -e HOME=/tmp \
    -e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e 'GIT_CONFIG_VALUE_0=*' \
    "$IDF_IMAGE" \
    bash tools/container-build.sh "$(id -u):$(id -g)" "$(case "${1:-}" in --dev) echo dev ;; --voice) echo voice ;; esac)"
