#!/usr/bin/env python3
"""Records Kuboli's serial console with host UTC timestamps, without resetting the board.

    ~/.venvs/esptool/bin/python tools/serial-log.py /dev/ttyACM0 LOGFILE [SECONDS]

For board tests (docs/STATUS.md): appends to LOGFILE until stopped or SECONDS have passed.
"""
import datetime
import sys
import time

import serial


def main():
    port, path = sys.argv[1], sys.argv[2]
    until = time.monotonic() + float(sys.argv[3]) if len(sys.argv) > 3 else None
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, 1
    s.dtr = False  # opening must not reset the board (as tools/set-clock.py)
    s.rts = False
    s.open()
    with open(path, "a", buffering=1, encoding="utf-8") as f:
        while until is None or time.monotonic() < until:
            line = s.readline()
            if line:
                stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%H:%M:%S.%f")[:-3]
                f.write(stamp + " " + line.decode("utf-8", "replace"))


if __name__ == "__main__":
    main()
