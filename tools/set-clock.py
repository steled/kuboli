#!/usr/bin/env python3
"""Sets Kuboli's clock from this PC over the USB cable (phase 8). No network involved.

Usage: tools/set-clock.py [--port /dev/ttyACM0] [--query]

Linux only (termios). Opening the port does not reset the board: the kernel raises DTR and
RTS on open, and clearing DTR before RTS would be the ESP32-S3's reset pattern, so RTS is
cleared first (docs/power.md).
"""
import argparse
import fcntl
import os
import struct
import sys
import termios
import time


def open_port(path):
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY)
    fcntl.ioctl(fd, termios.TIOCMBIC, struct.pack("I", termios.TIOCM_RTS))
    fcntl.ioctl(fd, termios.TIOCMBIC, struct.pack("I", termios.TIOCM_DTR))
    attrs = termios.tcgetattr(fd)
    attrs[2] &= ~termios.HUPCL
    attrs[3] &= ~(termios.ICANON | termios.ECHO)
    termios.tcsetattr(fd, termios.TCSANOW, attrs)
    os.set_blocking(fd, False)
    return fd


def wait_for(fd, prefix, timeout):
    end = time.time() + timeout
    buf = b""
    while time.time() < end:
        try:
            buf += os.read(fd, 4096)
        except BlockingIOError:
            time.sleep(0.05)
            continue
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            text = line.decode("utf-8", "replace")
            if "usbcmd:" in text:
                return text[text.index("usbcmd:"):].strip()
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--port", default="/dev/ttyACM0")
    ap.add_argument("--query", action="store_true", help="only report the board's clock")
    args = ap.parse_args()
    fd = open_port(args.port)
    try:
        if args.query:
            cmd = "TIME?"
        else:
            cmd = f"TIME {int(time.time())}"
        os.write(fd, (cmd + "\n").encode("ascii"))
        reply = wait_for(fd, "usbcmd:", 3.0)
    finally:
        os.close(fd)
    if reply is None:
        print("no reply from Kuboli (firmware too old, or another program holds the port?)")
        return 1
    print(reply)
    if not args.query:
        print(f"PC clock: {time.strftime('%Y-%m-%d %H:%M:%S UTC', time.gmtime())}")
    return 0 if " OK " in f" {reply} " else 1


if __name__ == "__main__":
    sys.exit(main())
