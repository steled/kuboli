#!/usr/bin/env bash
# Runs INSIDE the ESP-IDF container (called by tools/build.sh).
set -euo pipefail
OWNER="${1:-0:0}"
trap 'chown -R "$OWNER" /work/firmware/build /work/firmware/sdkconfig /work/firmware/dependencies.lock \
    /work/firmware/managed_components 2>/dev/null || true' EXIT

cd /work/firmware
idf.py build
idf.py size | tee build/size-report.txt

export NM=xtensa-esp32s3-elf-nm STRINGS=xtensa-esp32s3-elf-strings OBJCOPY=xtensa-esp32s3-elf-objcopy
/work/tools/network-gate.sh build/kuboli.elf sdkconfig | tee build/network-gate.txt
/work/tools/size-budget.sh build/kuboli.bin | tee -a build/size-report.txt
python3 /work/tools/check-partitions.py /work/firmware | tee -a build/size-report.txt

pip install --quiet esp-idf-sbom==1.4.0
esp-idf-sbom create build/project_description.json --output-file build/kuboli.spdx
# Report-only for now: policy for known IDF CVEs is decided after the first real run.
esp-idf-sbom check build/kuboli.spdx | tee build/sbom-check.txt || echo "WARNING: sbom check reported findings"
