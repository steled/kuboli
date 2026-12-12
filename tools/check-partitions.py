#!/usr/bin/env python3
"""Checks the partition table and boot settings for updates from the TF card (ADR 0021).

Usage: check-partitions.py FIRMWARE_DIR [BUILD]   (FIRMWARE_DIR/BUILD from a finished build, default build)

- The save game stays at 0x410000, 8 KB, forever (ADR 0009): moving it loses every Kuboli.
- Two app slots of equal size plus otadata; no factory app (the bootloader could fall back to an
  old factory image instead of the last good update).
- No overlaps, everything inside the 16 MB flash, apps aligned to 64 KB.
- The built app fits into a slot with room to grow.
- The bootloader rolls a new app back if it does not confirm itself; anti-rollback stays off
  (it burns eFuses).
- Flashing over USB initialises otadata (ota_data_initial.bin in flash_args), so the first boot
  after the change starts ota_0.
"""
import os
import sys

FLASH = 16 * 1024 * 1024
SAVE = (0x410000, 0x2000)
MIN_FREE = 512 * 1024  # an app slot keeps this much room for future firmware


def num(s):
    s = s.strip()
    mult = 1
    if s[-1:] in "KM":
        mult = 1024 if s[-1] == "K" else 1024 * 1024
        s = s[:-1]
    return int(s, 0) * mult


def main():
    fw = sys.argv[1] if len(sys.argv) > 1 else "firmware"
    errors = []
    build = os.path.join(fw, sys.argv[2] if len(sys.argv) > 2 else "build")
    # the table the build used: the voice trial has its own (ADR 0029), the save stays put there too
    table = "partitions.csv"
    built_cfg = os.path.join(build, "sdkconfig")
    if os.path.exists(built_cfg):
        with open(built_cfg) as f:
            for line in f:
                if line.startswith("CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="):
                    table = line.split("=", 1)[1].strip().strip('"')
    print("partition check: " + table)
    parts = {}
    with open(os.path.join(fw, table)) as f:
        for line in f:
            line = line.split("#")[0].strip()
            if not line:
                continue
            name, ptype, sub, off, size = [c.strip() for c in line.split(",")[:5]]
            parts[name] = (ptype, sub, num(off), num(size))

    def need(cond, msg):
        if not cond:
            errors.append(msg)

    save = parts.get("save")
    need(save is not None and save[2:] == SAVE, "save must stay at 0x410000, 8 KB (ADR 0009)")
    apps = sorted((p for p in parts.items() if p[1][0] == "app"), key=lambda p: p[1][2])
    need([a[1][1] for a in apps] == ["ota_0", "ota_1"], "apps must be exactly ota_0 and ota_1")
    need(len({a[1][3] for a in apps}) == 1, "ota_0 and ota_1 must be the same size")
    for name, (_, _, off, _) in apps:
        need(off % 0x10000 == 0, f"{name} must be aligned to 64 KB")
    otadata = [p for p in parts.values() if p[0] == "data" and p[1] == "ota"]
    need(len(otadata) == 1 and otadata[0][3] == 0x2000, "one otadata partition of 8 KB")
    spans = sorted((off, off + size, name) for name, (_, _, off, size) in parts.items())
    spans.insert(0, (0, 0x9000, "bootloader + partition table"))
    for (a0, a1, an), (b0, _, bn) in zip(spans, spans[1:]):
        need(a1 <= b0, f"{an} overlaps {bn}")
    need(spans[-1][1] <= FLASH, "the table reaches past the 16 MB flash")

    app = os.path.join(build, "kuboli.bin")
    if apps and os.path.exists(app):
        size = os.path.getsize(app)
        slot = apps[0][1][3]
        need(size + MIN_FREE <= slot, f"app {size} B leaves less than {MIN_FREE} B in a slot")
    with open(built_cfg if os.path.exists(built_cfg) else os.path.join(fw, "sdkconfig")) as f:
        cfg = f.read()
    need("CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y" in cfg, "the bootloader rollback must be on")
    need("CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK=y" not in cfg, "anti-rollback burns eFuses: keep off")
    args = os.path.join(build, "flash_args")
    if os.path.exists(args):
        with open(args) as f:
            need("ota_data_initial.bin" in f.read(), "flash_args must initialise otadata")

    for e in errors:
        print("partition check: " + e)
    print("partition check: " + ("FAILED" if errors else "ok"))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
