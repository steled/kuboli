#!/usr/bin/env python3
"""Switches off a forgotten PIN for Kuboli's parents' menu over the USB cable (needs a PC, so a
child cannot do it on the device). The game and all other settings stay as they are.

Usage: tools/pin-reset.py [--port /dev/ttyACM0]

Linux only (termios); the port is opened without resetting the board (see tools/set-clock.py).
"""
import argparse
import importlib.util
import os
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("set_clock", HERE / "set-clock.py")
set_clock = importlib.util.module_from_spec(spec)
spec.loader.exec_module(set_clock)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--port", default="/dev/ttyACM0")
    args = ap.parse_args()
    fd = set_clock.open_port(args.port)
    try:
        os.write(fd, b"PIN OFF\n")
        reply = set_clock.wait_for(fd, "usbcmd:", 3.0)
    finally:
        os.close(fd)
    if reply is None:
        print("no reply from Kuboli (firmware too old, or another program holds the port?)")
        return 1
    print(reply)
    return 0 if "OK PIN OFF" in reply else 1


if __name__ == "__main__":
    sys.exit(main())
