#!/usr/bin/env python3
"""Board self-test (ADR 0019 step 9): asks Kuboli to check its parts and shows the result.

    ~/.venvs/esptool/bin/python tools/selftest.py [PORT]     default /dev/ttyACM0
    python3 tools/selftest.py --parse LOGFILE               read a saved answer (tests)

Needs a developer build on the board (tools/build.sh --dev): SELFTEST is a developer command.
Exit status: 0 all passed, 1 a check failed, 2 no complete answer.
"""
import os
import re
import sys
import time

LINE = re.compile(r"SELFTEST (?P<name>.+?) (?P<res>PASS|FAIL|SKIP) (?P<detail>.*)$")
DONE = re.compile(r"SELFTEST DONE (?P<failed>\d+) failed")


def judge(text):
    """Returns (status, report lines) for the board's answer."""
    items, done = [], None
    for raw in text.splitlines():
        line = raw.strip()
        m = DONE.search(line)
        if m:
            done = int(m.group("failed"))
            continue
        m = LINE.search(line)
        if m:
            items.append((m.group("name"), m.group("res"), m.group("detail")))
    report = [f"{res:4}  {name:14} {detail}" for name, res, detail in items]
    if done is None:
        if "ERR unknown command" in text:
            report.append("no self-test: the board runs a normal build; flash a developer build "
                          "(tools/build.sh --dev, firmware/build-dev)")
        else:
            report.append("no complete answer from the board (cut off or no answer)")
        return 2, report
    failed = [name for name, res, _ in items if res == "FAIL"]
    if len(failed) != done:
        report.append(f"the board counts {done} failed, its lines show {len(failed)}")
        return 1, report
    report.append(f"failed: {', '.join(failed)}" if failed else "all checks passed")
    return (1 if failed else 0), report


def ask(port, seconds=15):
    """Sends SELFTEST without resetting the board and collects its answer."""
    import importlib.util
    spec = importlib.util.spec_from_file_location(
        "set_clock", os.path.join(os.path.dirname(__file__), "set-clock.py"))
    set_clock = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(set_clock)
    fd = set_clock.open_port(port)
    os.write(fd, b"SELFTEST\n")
    text, end = "", time.time() + seconds
    while time.time() < end and not DONE.search(text) and "ERR unknown command" not in text:
        try:
            text += os.read(fd, 4096).decode("utf-8", "replace")
        except BlockingIOError:
            time.sleep(0.05)
    os.close(fd)
    return text


def main():
    if len(sys.argv) > 2 and sys.argv[1] == "--parse":
        text = open(sys.argv[2], encoding="utf-8", errors="replace").read()
    else:
        text = ask(sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0")
    status, report = judge(text)
    print("\n".join(report))
    sys.exit(status)


if __name__ == "__main__":
    main()
