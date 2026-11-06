#!/usr/bin/env python3
"""How long Kuboli took, estimated from the commit history (user, 2026-11-06; README "Fun facts").

    tools/worktime.py [--lang de] [--input LOG] [--sessions FILE ...]   a Markdown table by topic

Commits less than GAP_MIN minutes apart belong to one session; a session counts from its first to
its last commit plus LEAD_MIN minutes for the start. Its time is shared equally among its commits,
and each commit goes to a topic by words in its message (first match in TOPICS). Time without a
commit (board tests, measuring nights, thinking, planning before the first commit) is missing, so
the real time is rather higher. LOG: lines "unix-time<TAB>subject" (default: git log).
FILE: times of the Claude Code sessions, lines "start<TAB>end" (tools/session-times.py, one file per
machine); their time outside the commit sessions is the row "planning and talks without a commit"
(user, 2026-11-06). Overlapping files count once.
"""
import argparse
import re
import subprocess
import sys

GAP_MIN = 60
LEAD_MIN = 15
# (English, German, pattern on the lower-case subject); the first match wins
TOPICS = [
    ("Power, battery, measurements", "Strom, Akku, Messungen",
     r"power|batter|akku|sleep|charge|measure|current|tc66|deep|idle|runtime|laufzeit|strom"),
    ("Tests, simulator, CI, releases", "Tests, Simulator, CI, Releases",
     r"^test|\(sim|simulator|\bci\b|golden|fuzz|coverage|selftest|release|verify|renovate|chore"
     r"|build\(|lockfile|gate|deps"),
    ("English variant", "Englische Variante",
     r"text|english|language|lang\b|i18n|translat|read-aloud"),
    ("Hardware, drivers, drawing", "Hardware, Treiber, Zeichnen",
     r"board|display|touch|audio|codec|pmu|imu|rtc|sdmmc|tf card|\(hw|hardware|flash|lvgl|draw"
     r"|layer|heap|i2s"),
    ("Game core, save game", "Spielkern, Spielstand",
     r"pet|core|save|storage|balanc|need|diary|star"),
    ("User interface, games, features", "Oberfläche, Spiele, Features",
     r"feat|ui|game|costume|teeth|night|timer|pin|theme|update|kuboli|face|fix"),
    ("Documentation, planning", "Doku, Planung", r"^docs|readme|adr|backlog|status|changelog"),
]
OTHER = ("Other", "Sonstiges")
PLANNING = ("Planning and talks without a commit", "Planung und Gespräche ohne Commit")


def topic(subject):
    s = subject.lower()
    for en, de, pattern in TOPICS:
        if re.search(pattern, s):
            return en, de
    return OTHER


def sessions(commits):
    """commits: (time, subject) sorted by time -> lists of commits"""
    out = []
    for c in commits:
        if out and c[0] - out[-1][-1][0] <= GAP_MIN * 60:
            out[-1].append(c)
        else:
            out.append([c])
    return out


def union(intervals):
    out = []
    for s, e in sorted(intervals):
        if out and s <= out[-1][1]:
            out[-1] = (out[-1][0], max(out[-1][1], e))
        else:
            out.append((s, e))
    return out


def outside(chats, busy):
    """seconds of the chats not covered by the busy intervals (both lists of (start, end))"""
    total = 0  # the commit sessions never overlap (more than GAP_MIN apart)
    for s, e in union(chats):
        covered = sum(max(0, min(e, be) - max(s, bs)) for bs, be in busy)
        total += e - s - covered
    return total


def hours_by_topic(commits, chats=()):
    commits = sorted(commits)
    spent = {}
    groups = sessions(commits)
    if chats:
        busy = [(g[0][0] - LEAD_MIN * 60, g[-1][0]) for g in groups]
        spent[PLANNING] = float(outside(chats, busy))
    for s in groups:
        share = (s[-1][0] - s[0][0] + LEAD_MIN * 60) / len(s)
        for _, subject in s:
            key = topic(subject)
            spent[key] = spent.get(key, 0.0) + share
    return {k: v / 3600 for k, v in spent.items()}, len(groups)


def read_log(path):
    if path:
        text = open(path, encoding="utf-8").read()
    else:
        text = subprocess.run(["git", "log", "--format=%at%x09%s"], capture_output=True,
                              text=True, check=True).stdout
    commits = []
    for line in text.splitlines():
        if "\t" in line:
            t, subject = line.split("\t", 1)
            commits.append((int(t), subject))
    return commits


def table(hours, n_sessions, lang):
    de = lang == "de"
    total = sum(hours.values())
    head = ("| Thema | Stunden | Anteil |" if de else "| Topic | Hours | Share |")
    rows = [head, "|---|---:|---:|"]
    for (en, ger), h in sorted(hours.items(), key=lambda kv: -kv[1]):
        h_txt = f"{h:.0f}"
        share = f"{100 * h / total:.0f} %" if total else "0 %"
        rows.append(f"| {ger if de else en} | {h_txt} | {share} |")
    rows.append(f"| **{'Summe' if de else 'Total'}** | **{total:.0f}** | |")
    note = (f"{n_sessions} Sitzungen" if de else f"{n_sessions} sessions")
    return "\n".join(rows) + "\n\n" + note


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lang", choices=("en", "de"), default="en")
    ap.add_argument("--input")
    ap.add_argument("--sessions", action="append", default=[])
    args = ap.parse_args(argv)
    chats = []
    for path in args.sessions:
        for line in open(path, encoding="utf-8"):
            parts = line.split("\t")
            if len(parts) == 2:
                chats.append((int(parts[0]), int(parts[1])))
    hours, n = hours_by_topic(read_log(args.input), chats)
    print(table(hours, n, args.lang))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
