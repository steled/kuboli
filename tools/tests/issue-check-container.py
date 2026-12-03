#!/usr/bin/env python3
"""Tries the issue check's container (ADR 0028): run by hand, needs Docker and a built simulator."""
import importlib.util
import pathlib
import sys

P = pathlib.Path(__file__).resolve().parents[1] / "issue-check" / "issue_check.py"
spec = importlib.util.spec_from_file_location("issue_check", P)
ic = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ic)
HEAD = '#include <stdio.h>\n#include <stdlib.h>\n#include <unistd.h>\n#include "sim.h"\nSIM_TEST(issue_scenario)\n{\n'
SHELL = HEAD + '    EXPECT(system("%s") != 0, "the container let it through");\n}\n'
CASES = [
    ("a test that holds", "passed", HEAD + '    run_for(1000);\n    EXPECT(ui_screen_is_on(), "dark");\n}\n', 900),
    ("a test that fails", "failed", HEAD + '    EXPECT(!ui_screen_is_on(), "lit");\n}\n', 900),
    ("a test that crashes", "crashed", HEAD + "    abort();\n}\n", 900),
    ("one that does not compile", "no_build", HEAD + "    nonsense;\n}\n", 900),
    ("no network device", "passed", SHELL % "ls /sys/class/net | grep -qv lo", 900),
    ("no name lookup", "passed", SHELL % "getent hosts github.com", 900),
    ("no home directories", "passed", SHELL % "ls /home/* /root 2>/dev/null | grep -q .", 900),
    ("not root", "passed", SHELL % "test `id -u` = 0", 900),
    ("sources are read-only", "passed", SHELL % "touch /src/x 2>/dev/null", 900),
    ("the system is read-only", "passed", SHELL % "touch /usr/x /etc/x 2>/dev/null", 900),
    ("no Docker socket", "passed", SHELL % "ls /var/run/docker.sock /run/docker.sock 2>/dev/null | grep -q .", 900),
    ("no credentials in the environment", "passed", SHELL % "env | grep -qiE 'token|key|secret|claude|gh_'", 900),
    ("no git history in the sources", "passed", SHELL % "find / -name .git -prune 2>/dev/null | grep -q .", 900),
    ("ends after the time limit", "timeout", HEAD + "    for (;;) {\n        sleep(1);\n    }\n}\n", 900),
]
bad = 0
for name, want, text, secs in CASES:
    if len(sys.argv) > 1 and sys.argv[1] not in name:
        continue
    code, out = ic.run_container(text, secs)
    got = ic.result(code, out)
    ok = got == want
    bad += not ok
    print("ok   " if ok else "FAIL ", name, "" if ok else f"got {got}, want {want}\n{out[-600:]}", flush=True)
sys.exit(bad)
