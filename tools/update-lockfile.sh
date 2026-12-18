#!/usr/bin/env bash
# Regenerates firmware/dependencies.lock from the idf_component.yml manifests in the pinned
# ESP-IDF container (CMake configure only, no build), and dependencies.voice.lock of the voice
# trial (ADR 0029: ESP-SR only there, configured like tools/container-build.sh voice). Used by the Renovate lockfile workflow and
# locally after changing a component version. Requires Docker.
set -euo pipefail
cd "$(dirname "$0")/.."
# shellcheck source=tools/idf-image.env
source tools/idf-image.env
docker run --rm \
    -v "$PWD":/work -w /work/firmware \
    -e IDF_TARGET=esp32s3 -e HOME=/tmp \
    -e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e 'GIT_CONFIG_VALUE_0=*' \
    "$IDF_IMAGE" \
    bash -c 'trap "chown -R $0 dependencies.lock dependencies.voice.lock managed_components build build-voice sdkconfig 2>/dev/null || true" EXIT
             idf.py reconfigure >/dev/null &&
             idf.py -B build-voice -D SDKCONFIG=build-voice/sdkconfig \
                 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.dev;sdkconfig.voice" \
                 -D KUBOLI_DEPENDENCIES_LOCK=dependencies.voice.lock reconfigure >/dev/null' \
    "$(id -u):$(id -g)"
git diff --stat -- firmware/dependencies.lock firmware/dependencies.voice.lock
