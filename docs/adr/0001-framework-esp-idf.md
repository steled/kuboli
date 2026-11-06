# ADR 0001: Framework: ESP-IDF 5.5.x (pinned)

Status: accepted (2026-10-09)

## Context
Waveshare supports the board with Arduino and ESP-IDF examples. According to the Waveshare repository, the ESP-IDF projects are tested with v5.5.5 and v6.0.2 (source: github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16). As of 2026-10-09, v6.0.2 is the latest stable version and v5.5.5 (2026-07-17) the latest of the 5.x line.

## Options
- Arduino
- ESP-IDF v6.0.2
- ESP-IDF v5.5.5

## Decision
ESP-IDF **5.5.x**, pinned by tag and image digest (start: v5.5.5; Renovate takes patch updates, currently v5.5.6, see `tools/idf-image.env`). v5.5 has long-term support, is tested by Waveshare and fitted LVGL 8.4 (ADR 0002, since superseded by LVGL 9); v6.0 brings breaking changes without benefit for this project.

## Consequences
Moving to v6.x needs an ADR of its own. The version is pinned identically in the devcontainer and in the CI (phase 2). Before phase 2, check that `esp-idf-sbom` and the Docker image are available for v5.5.5.
