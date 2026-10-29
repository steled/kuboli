#!/usr/bin/env python3
"""Logs a RDTech/JT TC66C USB power meter over Bluetooth LE (Phase 8 power measurements).

Runs on the Windows side (WSL has no Bluetooth): Python 3.12 with bleak 0.22.3 and
pycryptodome 3.21.0 in %USERPROFILE%\\kuboli-tc66\\venv (docs/power.md).

    python tc66c-log.py ADDRESS OUT.csv [SECONDS]

Writes one line per reading: UTC time, volts, milliamps, watts, mAh and mWh of group 0.
Protocol and key from https://sigrok.org/wiki/RDTech_TC66C; this meter's BT24-M module uses one
characteristic (FFE1) for both directions.
"""
import asyncio
import datetime
import struct
import sys
import time

from bleak import BleakClient
from Crypto.Cipher import AES

KEY = bytes([0x58, 0x21, 0xFA, 0x56, 0x01, 0xB2, 0xF0, 0x26, 0x87, 0xFF, 0x12, 0x04, 0x62, 0x2A,
             0x4F, 0xB0, 0x86, 0xF4, 0x02, 0x60, 0x81, 0x6F, 0x9A, 0x0B, 0xA7, 0xF1, 0x06, 0x61,
             0x9A, 0xB8, 0x72, 0x88])
CHAR = "0000ffe1-0000-1000-8000-00805f9b34fb"


async def main(addr, path, seconds):
    until = time.monotonic() + seconds if seconds else None
    buf = bytearray()
    async with BleakClient(addr, timeout=20) as c:
        await c.start_notify(CHAR, lambda _, d: buf.extend(d))
        with open(path, "a", buffering=1, encoding="utf-8") as f:
            while until is None or time.monotonic() < until:
                buf.clear()
                await c.write_gatt_char(CHAR, b"bgetva\r\n", response=False)
                for _ in range(20):
                    await asyncio.sleep(0.05)
                    if len(buf) >= 192:
                        break
                if len(buf) < 192:
                    continue
                d = AES.new(KEY, AES.MODE_ECB).decrypt(bytes(buf[:192]))
                if d[0:4] != b"pac1" or d[64:68] != b"pac2":
                    continue
                v, i, p = struct.unpack_from("<III", d, 48)
                mah, mwh = struct.unpack_from("<II", d, 64 + 8)
                stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%H:%M:%S.%f")[:-3]
                f.write(f"{stamp},{v * 1e-4:.4f},{i * 1e-2:.2f},{p * 1e-4:.4f},{mah},{mwh}\n")


if __name__ == "__main__":
    asyncio.run(main(sys.argv[1], sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 0))
