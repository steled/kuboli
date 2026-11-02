#!/usr/bin/env python3
"""Board self-test (ADR 0019 step 9): checks Kuboli's parts, then plays a few things through
on the real board (touches, position, keys over USB) and follows its trace.

    ~/.venvs/esptool/bin/python tools/selftest.py [PORT] [--hardware-only]
    python3 tools/selftest.py --parse LOGFILE               read a saved hardware answer (tests)

Needs a developer build on the board (tools/build.sh --dev). Never on a child's device: the
scenarios feed, tickle and turn Kuboli. Exit status: 0 all passed, 1 a check failed, 2 no
complete answer.
"""
import os
import re
import sys
import time

LINE = re.compile(r"SELFTEST (?P<name>.+?) (?P<res>PASS|FAIL|SKIP) (?P<detail>.*)$")
DONE = re.compile(r"SELFTEST DONE (?P<failed>\d+) failed")

# sounds as the board logs them ("sound N: ..."), ui.h ui_sound_t
SOUND_HAPPY, SOUND_GIGGLE = 2, 3

# The scenarios: (name, steps); a step sends a command and waits for a pattern in what the board
# says after it (a step marked POLL sends its command again until the pattern comes). Screen
# points: the buttons at the bottom (apple left), Kuboli in the middle.
POLL = "poll"
# as a child would: a key first, until the screen is on with Kuboli's home and its buttons (the
# board handles the key after its answer; a tap on a dark screen does not wake it, the first tap
# after the buttons faded only shows them again; board, 2026-11-01)
READY = [("KEY 0 300", r"OK KEY"),
         ("SCREEN?", r"OK SCREEN on, view home, buttons shown", POLL)]
SCENARIOS = [
    ("wake", READY),
    ("feed", READY + [("DRAG 87 410 240 290 800", r"ui: action feed \w+")]),
    ("tickle", READY + [("TAP 240 250", r"OK TAP"), ("TAP 240 250", r"OK TAP"),
                        ("TAP 240 250", rf"sound {SOUND_GIGGLE}:")]),
    # held longer than the scenario: once it ends, the real (flat) sensor counts as upright and
    # Kuboli would get up before "back on its feet" turns it upright (board, 2026-11-01)
    ("fall over", READY + [("TILT -1000 0 0 10000", r"ui: fell over 3"),
                           ("", rf"sound {SOUND_GIGGLE}:")]),
    ("back on its feet", READY + [("TILT 0 1000 0 2500", r"ui: fell over 0"),
                                  ("", rf"sound {SOUND_GIGGLE}:")]),
    # the soap from its button onto Kuboli, then rubbed back and forth (any result counts:
    # already clean is an answer too). The dragged item floats 85 px above the finger, so it
    # rubs at the mouth's height: when the teeth are due the button holds the toothbrush, which
    # wants 3000 px at the mouth (board, 2026-11-02)
    ("wash", READY + [("RUB 291 410 240 385 60 30 6000", r"ui: action (wash|brush|rub) \w+")]),
    # the ball button opens the game chooser; its cross closes it again
    ("play", READY + [("TAP 189 410", r"ui: game chooser"), ("TAP 240 418", r"OK TAP"),
                      ("SCREEN?", r"OK SCREEN on, view home", POLL)]),
]
ASLEEP = re.compile(r"OK STATE .*asleep (\d)")


def judge(text):
    """Returns (status, report lines) for the board's hardware answer."""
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
    report = [f"{res:4}  {name:16} {detail}" for name, res, detail in items]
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


class Serial:
    """The board's USB console, without resetting it."""

    def __init__(self, port):
        import importlib.util
        spec = importlib.util.spec_from_file_location(
            "set_clock", os.path.join(os.path.dirname(__file__), "set-clock.py"))
        set_clock = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(set_clock)
        self.fd = set_clock.open_port(port)

    def send(self, cmd):
        os.write(self.fd, (cmd + "\n").encode())

    def read(self):
        try:
            return os.read(self.fd, 4096).decode("utf-8", "replace")
        except BlockingIOError:
            time.sleep(0.05)
            return ""


def wait_for(board, pattern, seconds, seen="", again=None, every=0.5):
    """Reads until the pattern shows up; returns (ok, text, rest): rest is what came after the
    match, for the next step (two answers may arrive in one read). again: a command to send
    once more every few tenths of a second meanwhile."""
    text, end, nxt = seen, time.time() + seconds, time.time() + every
    while True:
        m = re.search(pattern, text)
        if m:
            return True, text, text[m.end():]
        if time.time() >= end:
            return False, text, ""
        if again and time.time() >= nxt:
            board.send(again)
            nxt = time.time() + every
        text += board.read()


PERF = re.compile(r"OK PERF frames (?P<frames>\d+) px (?P<px>\d+) refr_us (?P<refr>\d+) "
                  r"flush_us (?P<flush>\d+) max_us (?P<max>\d+) us (?P<us>\d+)")
SCREEN_PX = 480 * 480
# longest frame: inputs wait while LVGL draws; measured up to 101 ms on device 2 (2026-11-01)
MAX_FRAME_MS = 150


def perf_summary(text):
    """The board's drawing counts (PERF?): (ok, a few words), None without them. Not ok: a frame
    took longer than MAX_FRAME_MS. LVGL busy: share of
    the time LVGL holds the display lock for drawing (inputs wait meanwhile). ns/px: drawing a
    pixel, and handing it to the panel (the simulator's board timing estimates both together,
    ADR 0019 step 5)."""
    m = PERF.search(text)
    if not m:
        return None
    v = {k: int(x) for k, x in m.groupdict().items()}
    if not v["frames"] or not v["px"]:
        return True, "no frames drawn"
    fps = v["frames"] * 1e6 / v["us"]
    share = v["px"] / v["frames"] / SCREEN_PX
    draw = (v["refr"] - v["flush"]) * 1000 / v["px"]
    transfer = v["flush"] * 1000 / v["px"]
    words = (f"{fps:.1f} fps, {share:.0%} of the screen, longest {v['max'] / 1000:.0f} ms, "
             f"LVGL busy {v['refr'] / v['us']:.0%}, {draw:.0f} + {transfer:.0f} ns/px "
             "drawing + transfer")
    if v["max"] > MAX_FRAME_MS * 1000:
        return False, f"longest frame {v['max'] / 1000:.0f} ms (at most {MAX_FRAME_MS}): {words}"
    return True, words


def run_scenarios(board, seconds=10, pause=1.5):
    """Plays the scenarios; returns (failed count, report lines). A step waits up to seconds for
    its answer (rubbing takes 6 s, board 2026-11-02). Each one is measured from the
    moment Kuboli's home is ready (part 3: drawing counts, if the board has them)."""
    report, failed = [], 0
    # Kuboli asleep (night rest): touches, falls and games get no answer by design (ADR 0016)
    board.send("STATE")
    m = ASLEEP.search(wait_for(board, ASLEEP.pattern + "|ERR", seconds)[1])
    if m and m.group(1) == "1":
        return 0, [f"SKIP  {name:16} Kuboli schläft (Nachtruhe): tagsüber testen"
                   for name, _ in SCENARIOS]
    for name, steps in SCENARIOS:
        ok, why, rest = True, "", ""
        ready = len(READY) if steps[:len(READY)] == READY else 0
        steps = steps[:ready] + [("PERF START", r"OK PERF START|ERR")] + steps[ready:]
        for cmd, pattern, *mode in steps:
            if cmd:
                board.send(cmd)
                rest = ""  # a new command: only what comes after it counts
            again = cmd if mode == [POLL] else None
            ok, text, rest = wait_for(board, pattern, seconds, rest, again)
            if not ok:
                why = f"after '{cmd or '(waiting)'}' no '{pattern}'"
                if "ERR unknown command" in text:
                    why += " (a normal build? the inputs need a developer build)"
                screens = re.findall(r"OK SCREEN (.*)", text)
                if screens:
                    why += f" (last: {screens[-1].strip()})"
                break
        drawing = None
        if ok:
            board.send("PERF?")
            answer = wait_for(board, r"OK PERF frames.* us \d+\r?\n|ERR", seconds)[1]
            measured = perf_summary(answer)
            if measured:
                ok, drawing = measured
        report.append(f"{'PASS' if ok else 'FAIL':4}  {name:16} {why or drawing or ''}".rstrip())
        failed += not ok
        time.sleep(pause)  # let Kuboli settle between the scenarios
    return failed, report


def ask(board, seconds=15):
    board.send("SELFTEST")
    ok, text, rest = wait_for(board, r"SELFTEST DONE \d+ failed|ERR unknown command", seconds)
    return text


def main():
    args = sys.argv[1:]
    if len(args) == 2 and args[0] == "--parse":
        text = open(args[1], encoding="utf-8", errors="replace").read()
        status, report = judge(text)
        print("\n".join(report))
        sys.exit(status)
    hardware_only = "--hardware-only" in args
    ports = [a for a in args if not a.startswith("--")]
    board = Serial(ports[0] if ports else "/dev/ttyACM0")
    status, report = judge(ask(board))
    print("hardware:\n" + "\n".join(report))
    if status == 2 or hardware_only:
        sys.exit(status)
    failed, report = run_scenarios(board)
    print("\nscenarios:\n" + "\n".join(report))
    sys.exit(1 if status or failed else 0)


if __name__ == "__main__":
    main()
