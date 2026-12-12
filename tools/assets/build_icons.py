#!/usr/bin/env python3
"""Icon pipeline (ADR 0016): assets/icons/*.svg -> PNG (cairosvg) -> LVGL C arrays (A8).

The generated files in firmware/components/ui/assets/ are committed; CI regenerates them and
fails on any difference. Usage (from the repository root, in the venv of requirements.txt):
    tools/assets/build_icons.py [--lvgl firmware/managed_components/lvgl__lvgl] [--check]
"""
import argparse
import filecmp
import pathlib
import shutil
import subprocess
import sys
import tempfile

import cairosvg

ROOT = pathlib.Path(__file__).resolve().parents[2]
SRC = ROOT / "assets" / "icons"
OUT = ROOT / "firmware" / "components" / "ui" / "assets"
SIZES = (40, 64)  # needs bar / thought bubble, action buttons
# dragged items (feed and wash by dragging): drawn at this size instead of scaling at run time,
# which cost ~10 ms per frame in the software renderer (measured 2026-10-18)
# 24: the star diary in the parents' menu (2026-10-29)
# only these sizes (no 40/64): a number is a square, (w, h) a tall part
# Halloween (user, 2026-10-31): the witch hat about 0.6 of the body (150/185/215 px per stage);
# band and buckle cut to their own area of the 96/112/128 hat (no full squares of nothing)
ONLY_SIZES = {"mic": (64,),  # the voice trial's "listening" bubble (ADR 0029)
              "witchhat": (96, 112, 128), "witchhat_rim": (96, 112, 128),
              "witchhat_band": ((48, 11), (56, 12), (64, 14)),
              "witchhat_buckle": ((14, 14), (16, 16), (18, 18)), "bat": (40,),
              # Nikolaus (user, 2026-11-01, mockup A): drawn in the big body's pixels (215), each
              # layer cut to its own area and scaled to the body per stage (150/185/215)
              "santahat": ((137, 63), (169, 77), (196, 90)),
              "santahat_rim": ((137, 63), (169, 77), (196, 90)),
              "santahat_band": ((127, 20), (157, 24), (182, 28)),
              "santahat_pompom": ((22, 22), (28, 28), (32, 32)),
              # Christmas (user, 2026-11-01, mockup A): a present and its ribbon as two layers
              "gift": (40,), "gift_ribbon": (40,),
              # New Year's Eve (user, 2026-11-02, mockup D in black): a party hat in layers like
              # the Santa hat, stripes and tinsel cut to their own areas
              "newyearhat": ((66, 69), (82, 85), (95, 99)),
              "newyearhat_rim": ((66, 69), (82, 85), (95, 99)),
              "newyearhat_stripes": ((52, 37), (65, 46), (75, 53)),
              "newyearhat_tinsel": ((24, 17), (29, 21), (34, 24)), "firework": (40,),
              # Easter (user, 2026-11-02, mockup A): bunny ears on a headband in layers like the
              # Santa hat; an egg and its paint (zigzag, dots) as two layers like the present
              "bunnyears": ((87, 66), (107, 81), (124, 94)),
              "bunnyears_rim": ((87, 66), (107, 81), (124, 94)),
              "bunnyears_inner": ((71, 45), (88, 55), (102, 64)),
              "bunnyears_band": ((95, 13), (117, 16), (136, 19)), "egg": (40,),
              "egg_zigzag": (40,), "egg_dots": (40,),
              # Nikolaus (user, 2026-11-02, mockup A): a bishop's mitre in layers like the Santa
              # hat; a boot as big as the mockup with its fur cuff, a mandarin and a chocolate bar
              # each cut to their own area
              "mitre": ((70, 75), (86, 93), (100, 108)),
              "mitre_rim": ((70, 75), (86, 93), (100, 108)),
              "mitre_band": ((70, 11), (86, 14), (100, 16)),
              "mitre_stripe": ((10, 60), (12, 74), (14, 86)), "boot": ((41, 58),),
              "boot_cuff": ((26, 9),), "mandarin": (16,), "chocolate": ((8, 16),),
              # clean teeth sparkle (user, 2026-11-03, mockup B)
              "sparkle": (12, 18)}
EXTRA_SIZES = {"apple": (24, 112), "ball": (24,), "bolt": (24,), "drop": (24,), "soap": (112,), "toothbrush": (112,), "partyhat": (80, 96), "hourglass": (24,), "star": (24, 112)}


def build(lvgl: pathlib.Path, out: pathlib.Path) -> list[str]:
    script = lvgl / "scripts" / "LVGLImage.py"
    if not script.is_file():
        sys.exit(f"{script} not found: run tools/build.sh once so the pinned LVGL is downloaded")
    out.mkdir(parents=True, exist_ok=True)
    names = []
    with tempfile.TemporaryDirectory() as tmp:
        for svg in sorted(SRC.glob("*.svg")):
            for size in ONLY_SIZES.get(svg.stem, SIZES + EXTRA_SIZES.get(svg.stem, ())):
                w, h = size if isinstance(size, tuple) else (size, size)
                name = f"icon_{svg.stem}_{size[1] if isinstance(size, tuple) else size}"
                png = pathlib.Path(tmp) / f"{name}.png"
                cairosvg.svg2png(url=str(svg), write_to=str(png), output_width=w,
                                 output_height=h)
                subprocess.run([sys.executable, str(script), "--ofmt", "C", "--cf", "A8",
                                "--name", name, "-o", str(out), str(png)], check=True,
                               stdout=subprocess.DEVNULL)
                names.append(name)
    header = ["/* Generated by tools/assets/build_icons.py from the SVGs in assets/icons. Do not edit. */",
              "#pragma once", "", '#include "lvgl.h"', ""]
    header += [f"LV_IMAGE_DECLARE({n});" for n in names]
    (out / "ui_icons.h").write_text("\n".join(header) + "\n")
    return names


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--lvgl", type=pathlib.Path,
                    default=ROOT / "firmware" / "managed_components" / "lvgl__lvgl")
    ap.add_argument("--check", action="store_true",
                    help="build into a temp dir and fail if the committed files differ")
    args = ap.parse_args()
    if not args.check:
        names = build(args.lvgl, OUT)
        print(f"{len(names)} icons written to {OUT.relative_to(ROOT)}")
        return
    with tempfile.TemporaryDirectory() as tmp:
        build(args.lvgl, pathlib.Path(tmp))
        # only this pipeline's files: the fonts in the same folder come from build_fonts.sh
        ours = [p.name for p in OUT.iterdir() if p.name.startswith("icon_") or p.name == "ui_icons.h"]
        cmp = filecmp.dircmp(tmp, OUT)
        stale = sorted(set(ours) - set(cmp.left_list))
        if cmp.diff_files or cmp.left_only or stale:
            sys.exit(f"icons out of date: diff={cmp.diff_files} new={cmp.left_only} "
                     f"stale={stale}; run tools/assets/build_icons.py")
    print("icons up to date")


if __name__ == "__main__":
    main()
