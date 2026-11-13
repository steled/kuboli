"""Copies selected simulator scenes into docs/images/ for the README and the children's page
(docs/kids.md), as optimized PNG.

Usage: python tools/assets/readme_shots.py SCENES_DIR
SCENES_DIR comes from `kuboli_sim --scenes SCENES_DIR` (simulator/, ADR 0016).
"""
import pathlib
import sys

from PIL import Image, ImageEnhance

# scene file -> published name (README order)
SHOTS = {
    "00b-geschenk-wackelt": "kuboli-geschenk",
    "01-baby-froehlich": "kuboli-baby",
    "05b-apfel-ziehen": "kuboli-fuettern",
    "05e-einseifen": "kuboli-waschen",
    "05l-zaehne-putzen": "kuboli-zaehne",
    "54-spiele-auswahl-fuenf": "kuboli-spiele",
    "04q-faellt-streifen": "kuboli-umfallen",
    "41b-stern-fliegt": "kuboli-stern",
    "41d-kinder-menue": "kuboli-looks",
    "08-nacht-schlaeft": "kuboli-nacht",
    "10h-timer-abgelaufen": "kuboli-timer",
    "12d-eltern-sterne": "kuboli-eltern-menue",
    # the children's page (docs/kids.md)
    "04d-gestreichelt": "kuboli-streicheln",
    "04f-winkt": "kuboli-winkt",
    "60f-nachtlicht-mond-oben": "kuboli-nachtlicht",
}
# the night light is drawn very dark on purpose (a dark room): scaled so that its brightest pixel
# is about 230 of 255 and it can be seen on a page or a print; the alt text says so
BRIGHTEN = {"kuboli-nachtlicht": 230.0}
SIZE = 360
# strips: scenes side by side, cut between the top bar and the buttons (the baby, whose hats and
# ears stay below the bar): birthday and the costumes for special days
STRIPS = {
    "kuboli-kostueme": ["m-baby-klassisch-froh-hut-aufrecht", "70-halloween-baby",
                        "71-nikolaus-baby", "73-weihnachten-baby", "74-silvester-baby",
                        "75-ostern-baby"],
}
STRIP_CROP = (20, 105, 460, 355)
STRIP_TILE = 200


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    src = pathlib.Path(sys.argv[1])
    out = pathlib.Path(__file__).resolve().parents[2] / "docs" / "images"
    out.mkdir(parents=True, exist_ok=True)
    for scene, name in SHOTS.items():
        with Image.open(src / f"{scene}.png") as im:
            im = im.convert("RGB").resize((SIZE, SIZE), Image.LANCZOS)
            if name in BRIGHTEN:  # the brightest pixel to about 230 of 255
                top = max(hi for _, hi in im.getextrema())
                im = ImageEnhance.Brightness(im).enhance(BRIGHTEN[name] / max(top, 1))
            im.save(out / f"{name}.png", optimize=True)
        print(f"{name}.png")
    x0, y0, x1, y1 = STRIP_CROP
    tile = (STRIP_TILE, round(STRIP_TILE * (y1 - y0) / (x1 - x0)))
    for name, scenes in STRIPS.items():
        strip = Image.new("RGB", (tile[0] * len(scenes), tile[1]), "black")
        for i, scene in enumerate(scenes):
            with Image.open(src / f"{scene}.png") as im:
                im = im.convert("RGB").crop(STRIP_CROP).resize(tile, Image.LANCZOS)
                strip.paste(im, (i * tile[0], 0))
        strip.save(out / f"{name}.png", optimize=True)
        print(f"{name}.png")
    return 0


if __name__ == "__main__":
    sys.exit(main())
