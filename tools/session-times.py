#!/usr/bin/env python3
"""When we worked with Claude Code on Kuboli, from its local session transcripts (user, 2026-11-06).

    tools/session-times.py [--projects DIR] [--out FILE]

Reads the transcripts of every project folder whose name ends in "kuboli" (default DIR:
~/.claude/projects) and writes only times: one line "start<TAB>end" (unix seconds) per stretch of
messages less than GAP_MIN minutes apart. No content leaves the transcripts. The lines already in
FILE (default .worktime/sessions-local.tsv, git-ignored) are kept and merged with the new ones:
Claude Code deletes transcripts after some time (30 days by default), the times stay here.
tools/worktime.py --sessions FILE then counts the time without a commit as planning and talks.
"""
import argparse
import datetime
import json
import pathlib
import sys

GAP_MIN = 30


def stamps(projects):
    out = []
    for d in sorted(pathlib.Path(projects).iterdir()):
        if not d.is_dir() or not d.name.lower().endswith("kuboli"):
            continue
        for f in sorted(d.rglob("*.jsonl")):
            for line in f.read_text(encoding="utf-8", errors="replace").splitlines():
                try:
                    entry = json.loads(line)
                except ValueError:
                    continue
                t = entry.get("timestamp") if isinstance(entry, dict) else None
                if entry.get("type") in ("user", "assistant") and isinstance(t, str):
                    when = datetime.datetime.fromisoformat(t.replace("Z", "+00:00"))
                    out.append(int(when.timestamp()))
    return out


def merge(intervals, gap):
    """(start, end) pairs -> sorted, merged where they overlap or are at most gap apart"""
    out = []
    for s, e in sorted(intervals):
        if out and s - out[-1][1] <= gap:
            out[-1] = (out[-1][0], max(out[-1][1], e))
        else:
            out.append((s, e))
    return out


def read_intervals(path):
    out = []
    p = pathlib.Path(path)
    if p.exists():
        for line in p.read_text(encoding="utf-8").splitlines():
            parts = line.split("\t")
            if len(parts) == 2:
                out.append((int(parts[0]), int(parts[1])))
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--projects", default=str(pathlib.Path.home() / ".claude" / "projects"))
    ap.add_argument("--out", default=str(pathlib.Path(__file__).resolve().parent.parent /
                                         ".worktime" / "sessions-local.tsv"))
    args = ap.parse_args(argv)
    new = [(t, t) for t in stamps(args.projects)]
    merged = merge(read_intervals(args.out) + new, GAP_MIN * 60)
    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("".join(f"{s}\t{e}\n" for s, e in merged), encoding="utf-8")
    hours = sum(e - s for s, e in merged) / 3600
    print(f"{len(merged)} stretches, {hours:.0f} h, in {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
