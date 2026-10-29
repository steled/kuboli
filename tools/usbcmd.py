#!/usr/bin/env python3
"""Sends one USB command to Kuboli without resetting it and prints the console for a while.

    ~/.venvs/esptool/bin/python tools/usbcmd.py "EVENTS" [SECONDS] [PORT]

Commands: firmware/main/usbcmd.c (TIME?, PM, EVENTS, CRASH, LOG, MEASURE, ...).
"""
import importlib.util
import os
import sys
import time

spec = importlib.util.spec_from_file_location(
    "set_clock", os.path.join(os.path.dirname(__file__), "set-clock.py"))
set_clock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(set_clock)


def main():
    cmd = sys.argv[1]
    seconds = float(sys.argv[2]) if len(sys.argv) > 2 else 2
    port = sys.argv[3] if len(sys.argv) > 3 else "/dev/ttyACM0"
    fd = set_clock.open_port(port)
    os.write(fd, (cmd + "\n").encode())
    end = time.time() + seconds
    while time.time() < end:
        try:
            sys.stdout.write(os.read(fd, 4096).decode("utf-8", "replace"))
            sys.stdout.flush()
        except BlockingIOError:
            time.sleep(0.05)
    os.close(fd)


if __name__ == "__main__":
    main()
