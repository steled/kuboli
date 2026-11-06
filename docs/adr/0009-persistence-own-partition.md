# ADR 0009: Persistence: own partition, A/B slots with CRC

Status: accepted (2026-10-09)

## Context
The save game has to survive power cuts and firmware updates.

## Options
NVS or an own partition

## Decision
An own partition with two slots (A/B), version number and CRC, atomic writes.

## Consequences
An own parser, which is fuzzed (phase 7); migration logic is needed.

**Amendment 2026-10-20:** behind `save` (0x410000) there is now the partition `coredump` (0x420000, 128 KB) for crash diagnosis. Position and size of `save` stay the same; flashing the new partition table leaves the save game in place (checked on the board: `persist: load: ok`).

**Amendment 2026-10-23:** two app slots for updates from the TF card ([ADR 0021](0021-updates.md)); `save` stays at 0x410000, 8 KB. `tools/check-partitions.py` stops `save` from moving on every build. Checked on the board: the save game loaded after the change.
