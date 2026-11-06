# ADR 0007: No network in the standard build

Status: accepted (2026-10-09)

## Context
Privacy and child safety come first.

## Options
Network optional, or none at all

## Decision
Wi-Fi, BT and lwIP are not compiled in; proven by the CI network gate. Since 2026-10-29 the same gate also checks the microphone lock ([ADR 0024](0024-mikrofon-sperre.md)) and has tests of its own (`tools/tests/test-network-gate.sh`); before, a read error of `objcopy` silently skipped the URL search. Phase 10 is dropped; a later option would only be NTP in a separate build.

## Consequences
Time only from the RTC; the device is flashed over USB, or updated from the TF card ([ADR 0021](0021-updates.md)).
