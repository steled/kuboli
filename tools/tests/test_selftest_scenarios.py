"""tools/selftest.py's scenarios against a pretend board (ADR 0019 step 9)."""
import importlib.util
import os
import sys

spec = importlib.util.spec_from_file_location(
    "selftest", os.path.join(os.path.dirname(__file__), "..", "selftest.py"))
st = importlib.util.module_from_spec(spec)
spec.loader.exec_module(st)


class FakeBoard:
    """Answers each command with a canned text; drop: commands whose answer goes missing."""

    def __init__(self, answers, drop=()):
        self.answers, self.drop, self.out = answers, drop, []

    def send(self, cmd):
        if cmd not in self.drop:
            self.out.append(self.answers.get(cmd, "W (1) usbcmd: ERR unknown command\n"))

    def read(self):
        return self.out.pop(0) if self.out else ""


GOOD = {
    "KEY 0 300": "I (1) usbcmd: OK KEY 0 300\n",
    "SCREEN?": "I (2) usbcmd: OK SCREEN on, view home, buttons shown\n",
    "DRAG 87 410 240 290 800": "I (3) ui: action feed full\nI (3) usbcmd: OK DRAG\n",
    "TAP 240 250": "I (4) usbcmd: OK TAP 240 250\nI (4) kuboli: sound 3: ESP_OK, 248 ms\n",
    "TILT -1000 0 0 10000": "I (5) ui: fell over 3\nI (6) kuboli: sound 3: ESP_OK\n",
    "TILT 0 1000 0 2500": "I (7) ui: fell over 0\nI (8) kuboli: sound 3: ESP_OK\n",
    "RUB 291 410 240 385 60 30 6000": "I (9) ui: action brush ok\nI (9) usbcmd: OK RUB\n",
    "TAP 189 410": "I (10) ui: game chooser\nI (10) usbcmd: OK TAP 189 410\n",
    "TAP 240 418": "I (11) usbcmd: OK TAP 240 418\n",
}

fails = 0


def check(name, want, got):
    global fails
    print(("ok    " if want == got else "FAIL  ") + name + ("" if want == got else f": {got}"))
    fails += want != got


n, report = st.run_scenarios(FakeBoard(GOOD), seconds=0.2, pause=0)
check("all scenarios pass", 0, n)
check("one line per scenario", len(st.SCENARIOS), len(report))

broken = dict(GOOD, **{"TILT -1000 0 0 10000": "I (5) ui: fell over 0\n"})
n, report = st.run_scenarios(FakeBoard(broken), seconds=0.2, pause=0)
check("a wrong fall fails", 1, n)
check("the failing scenario is named", True, any(r.startswith("FAIL  fall over") for r in report))

n, report = st.run_scenarios(FakeBoard(GOOD, drop={"SCREEN?"}), seconds=0.2, pause=0)
check("no screen answer fails every scenario", len(st.SCENARIOS), n)

class LateBoard(FakeBoard):
    """Switches the screen on only some time after the key, as the real board does."""

    def __init__(self, answers, late):
        super().__init__(answers)
        self.late, self.asked = late, 0

    def send(self, cmd):
        if cmd == "SCREEN?":
            self.asked += 1
            on = self.asked > self.late
            self.out.append(f"I (2) usbcmd: OK SCREEN {'on' if on else 'off'}, view home, "
                            f"buttons {'shown' if on else 'hidden'}\n")
        else:
            super().send(cmd)


n, report = st.run_scenarios(LateBoard(GOOD, late=1), seconds=1.2, pause=0)
check("a late screen is asked again", 0, n)

menu = dict(GOOD, **{"SCREEN?": "I (2) usbcmd: OK SCREEN on, view kids, buttons shown\n"})
n, report = st.run_scenarios(FakeBoard(menu), seconds=0.2, pause=0)
check("an open menu fails every scenario", len(st.SCENARIOS), n)
check("it says what was open", True, "view kids" in report[1])

n, report = st.run_scenarios(FakeBoard({}), seconds=0.2, pause=0)
check("a normal build fails everything", len(st.SCENARIOS), n)
check("it says why", True, "developer build" in report[0])

# drawing counts (part 3): one frame a refresh that sent something to the panel
PERF = ("I (9) usbcmd: OK PERF frames 30 px 3456000 refr_us 900000 flush_us 300000 max_us 61000 "
        "us 2000000\n")
check("drawing summary", (True, "15.0 fps, 50% of the screen, longest 61 ms, LVGL busy 45%, "
                                "174 + 87 ns/px drawing + transfer"),
      st.perf_summary(PERF))
check("no frames", (True, "no frames drawn"),
      st.perf_summary("I (9) usbcmd: OK PERF frames 0 px 0 refr_us 0 flush_us 0 max_us 0 "
                      "us 2000000\n"))
check("no counts", None, st.perf_summary("I (9) usbcmd: ERR PERF display busy\n"))

slow = PERF.replace("max_us 61000", "max_us 151000")
check("a frame over 150 ms fails", (False, "longest frame 151 ms (at most 150)"),
      (st.perf_summary(slow)[0], st.perf_summary(slow)[1].split(": ")[0]))
n, report = st.run_scenarios(FakeBoard(dict(GOOD, **{"PERF START": "I (9) usbcmd: OK PERF START\n",
                                                     "PERF?": slow})), seconds=0.2, pause=0)
check("a slow frame fails the scenario", len(st.SCENARIOS), n)

measured = dict(GOOD, **{"PERF START": "I (9) usbcmd: OK PERF START\n", "PERF?": PERF})
n, report = st.run_scenarios(FakeBoard(measured), seconds=0.2, pause=0)
check("measured scenarios pass", 0, n)
check("each scenario shows its drawing", True, all("15.0 fps" in r for r in report))
n, report = st.run_scenarios(FakeBoard(GOOD), seconds=0.2, pause=0)
check("without counts the scenarios still pass", 0, n)

# asleep (night rest): the scenarios need an awake Kuboli, they are skipped and say why
asleep = dict(GOOD, STATE="I (1) usbcmd: OK STATE needs 76/90/88/89 %, asleep 1, today sad 0\n")
n, report = st.run_scenarios(FakeBoard(asleep), seconds=0.2, pause=0)
check("asleep: nothing fails", 0, n)
check("asleep: every scenario skipped", len(st.SCENARIOS),
      sum(r.startswith("SKIP") and "schläft" in r for r in report))
awake = dict(GOOD, STATE="I (1) usbcmd: OK STATE needs 76/90/88/89 %, asleep 0, today sad 0\n")
n, report = st.run_scenarios(FakeBoard(awake), seconds=0.2, pause=0)
check("awake: all scenarios run", 0, n)
check("awake: none skipped", 0, sum(r.startswith("SKIP") for r in report))
check("wash and play are scenarios", True,
      {"wash", "play"} <= {name for name, _ in st.SCENARIOS})

# every command fits the board's line (usbcmd.c CMD_LINE_MAX, the terminating zero included):
# a longer one is refused with "ERR line too long" (board, 2026-11-02: the wash path was 150)
import re as _re
src = open(os.path.join(os.path.dirname(__file__), "..", "..", "firmware", "main", "usbcmd.c")).read()
limit = int(_re.search(r"#define CMD_LINE_MAX (\d+)", src).group(1))
too_long = [cmd for _, steps in st.SCENARIOS for cmd, *_ in steps if len(cmd) >= limit]
check("every command fits the board's line", [], too_long)

print(f"{fails} failed")
sys.exit(1 if fails else 0)
