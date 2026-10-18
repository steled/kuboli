"""Copies selected simulator scenes into docs/images/ for the README (optimized PNG).

Usage: python tools/assets/readme_shots.py SCENES_DIR
SCENES_DIR comes from `kuboli_sim --scenes SCENES_DIR` (simulator/, ADR 0016).
"""
import pathlib
import sys

from PIL import Image

# scene file -> published name (README order)
SHOTS = {
    "01-baby-froehlich": "kuboli-baby",
    "05b-apfel-ziehen": "kuboli-fuettern",
    "05e-einseifen": "kuboli-waschen",
    "06-gross-spielt": "kuboli-spielt",
    "04f-winkt": "kuboli-winkt",
    "08-nacht-schlaeft": "kuboli-nacht",
    "06b-muss-ausruhen": "kuboli-ausruhen",
    "10b-akku-leer": "kuboli-akku",
    "11-eltern-uhr": "kuboli-eltern-menue",
}
SIZE = 360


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
            im.save(out / f"{name}.png", optimize=True)
        print(f"{name}.png")
    return 0


if __name__ == "__main__":
    sys.exit(main())
