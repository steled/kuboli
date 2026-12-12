#!/usr/bin/env bash
# Runs INSIDE the ESP-IDF container (called by tools/build.sh).
#   container-build.sh OWNER [dev|voice]   dev: developer build into build-dev (USB test commands
#   on); voice: the voice trial into build-voice (ADR 0029), the developer build with the microphone
set -euo pipefail
OWNER="${1:-0:0}"
B=build
idf=(idf.py)
if [[ "${2:-}" == dev ]]; then
    # its own build folder and configuration: a normal build never picks up the developer
    # settings (finding B4, docs/security-report.md)
    B=build-dev
    idf=(idf.py -B build-dev -D SDKCONFIG=build-dev/sdkconfig
         -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.dev")
    SDK=build-dev/sdkconfig
elif [[ "${2:-}" == voice ]]; then
    B=build-voice
    idf=(idf.py -B build-voice -D SDKCONFIG=build-voice/sdkconfig
         -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.dev;sdkconfig.voice"
         -D KUBOLI_DEPENDENCIES_LOCK=dependencies.voice.lock) # ESP-SR: a lockfile of its own
    SDK=build-voice/sdkconfig
else
    SDK=sdkconfig
fi
trap 'chown -R "$OWNER" /work/firmware/build /work/firmware/build-dev /work/firmware/build-voice /work/firmware/sdkconfig \
    /work/firmware/dependencies.lock /work/firmware/dependencies.voice.lock /work/firmware/managed_components 2>/dev/null || true' EXIT

cd /work/firmware
# a new setting in the defaults reaches an existing sdkconfig only if it is generated anew
# (ESP-IDF keeps every option already in it; 2026-11-03)
defaults=(sdkconfig.defaults)
[[ "$B" == build-dev || "$B" == build-voice ]] && defaults+=(sdkconfig.dev)
[[ "$B" == build-voice ]] && defaults+=(sdkconfig.voice)
for d in "${defaults[@]}"; do
    if [[ -f "$SDK" && "$d" -nt "$SDK" ]]; then
        echo "$d is newer than $SDK: generating it anew"
        rm -f "$SDK"
        "${idf[@]}" reconfigure >/dev/null
    fi
done
# bit-identical builds (2026-11-03): __DATE__ and __TIME__ are the commit's time, not the build's
export SOURCE_DATE_EPOCH="$(git log -1 --format=%ct 2>/dev/null || date +%s)"
# ESP-IDF reads the version (git describe) only when it configures; after a new commit a build
# kept the old one (2026-11-02), and the TF card update compares versions (ADR 0021)
want="$(git describe --always --tags --dirty 2>/dev/null || true)"
built() { python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["project_version"])' \
    "$B/project_description.json" 2>/dev/null || true; }
if [[ -n "$want" && -f "$B/project_description.json" && "$(built)" != "$want" ]]; then
    echo "version $(built) -> $want: reconfigure"
    "${idf[@]}" reconfigure >/dev/null
fi
"${idf[@]}" build
if [[ -n "$want" && ! -f version.txt && "$(built)" != "$want" ]]; then
    echo "VERSION FAIL: built $(built), the tree is $want"
    exit 1
fi
"${idf[@]}" size | tee "$B/size-report.txt"

export NM=xtensa-esp32s3-elf-nm STRINGS=xtensa-esp32s3-elf-strings OBJCOPY=xtensa-esp32s3-elf-objcopy
/work/tools/network-gate.sh "$B/kuboli.elf" "$SDK" | tee "$B/network-gate.txt"
if [[ "$B" == build ]]; then
    # the README checklist follows this firmware (phase 11): its facts must be the committed
    # ones, which the host tests compare with the README
    if ! diff <(grep '^FACT' "$B/network-gate.txt") <(grep '^FACT' /work/tools/firmware-facts.txt); then
        echo "FACTS FAIL: this firmware's facts differ from tools/firmware-facts.txt; update it and"
        echo "  run tools/readme-facts.py --update tools/firmware-facts.txt README.md README.de.md"
        exit 1
    fi
    # does the radio test on the device (B6) still hold? a note, not a failure (ADR 0026's sibling,
    # tools/radio-check.sh)
    /work/tools/radio-check.sh "$B" | tee "$B/radio-check.txt"
fi
# one file from address 0 for flashing in the browser (docs/install.md, user 2026-11-13); it
# ends with the app, so the save game further up is not touched
(cd "$B" && esptool.py --chip esp32s3 merge_bin -o kuboli-full.bin @flash_args)
/work/tools/size-budget.sh "$B/kuboli.bin" | tee -a "$B/size-report.txt"
python3 /work/tools/check-partitions.py /work/firmware "$B" | tee -a "$B/size-report.txt"

PIP_DISABLE_PIP_VERSION_CHECK=1 pip install --quiet esp-idf-sbom==1.5.0
esp-idf-sbom create "$B/project_description.json" --output-file "$B/kuboli.spdx"
# Report-only for now: policy for known IDF CVEs is decided after the first real run.
esp-idf-sbom --no-hint check "$B/kuboli.spdx" | tee "$B/sbom-check.txt" || echo "WARNING: sbom check reported findings"
