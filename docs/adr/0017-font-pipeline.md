# ADR 0017: A font with umlauts

Status: accepted (2026-10-18)

## Context
The Montserrat fonts built into LVGL contain only ASCII (0x20–0x7F) and the LVGL symbols. So texts such as "Bedürfnisse", "groß" or "Lautstärke" had to appear as "Beduerf.", "gross" and "Lautstaerke" ([backlog.md](../backlog.md) #10). Needed:
- Montserrat in 14 px (admin info) and 24 px (menus, speech bubble, diagnosis) as before
- Latin-1 (ä ö ü Ä Ö Ü ß, °, ·), plus German quotation marks, the en dash, the ellipsis, €
- the LVGL symbols as before (`LV_SYMBOL_LEFT` etc.)
- reproducible and from a clean source ([CONTRIBUTING.md](../../CONTRIBUTING.md) rules 6 and 8)

## Options
1. **`lv_font_conv`** (the official LVGL converter, Node.js) generates C files in LVGL's format; the font is in flash, rasterised.
2. **Tiny TTF** (part of LVGL): the TTF file is in flash and rasterised at run time. Costs computing time and RAM for the glyph cache; the rendering depends on the run-time cache.
3. **An own converter in Python** (e.g. with FreeType): no Node needed, but the LVGL font format would have to be rebuilt and maintained.

## Decision
Option 1:
- **Source:** `Montserrat-Medium.ttf` and `FontAwesome5-Solid+Brands+Regular.woff` from `scripts/built_in_font/` of LVGL 9.5.0 (since 9.6.0 under `scripts/generators/built_in_font/`, the same SHA-256). These are the same files LVGL generates its built-in fonts from. The LVGL archive is pinned by commit and SHA-256 in the simulator; the script also checks the SHA-256 of both font files. No font binaries are in the repository.
- **Tool:** `lv_font_conv` 1.5.3, pinned through `tools/assets/fonts/package-lock.json` with integrity hashes, run in `node:22.23.3-alpine` (pinned by digest) through Docker. No Node is needed on the development machine or in the CI.
- **Options** as for LVGL's built-in fonts: 4 bpp, uncompressed, the fast kerning format, the same symbol list as `built_in_font_gen.py`.
- **Output:** `kuboli_font_14` and `kuboli_font_24` in `firmware/components/ui/assets/`, declared in `ui/include/ui_fonts.h`. The files are checked in; the CI generates them again and checks that nothing differs (`tools/assets/build_fonts.sh LVGL_SRC --check`).
- The name "Font Awesome" is reserved in its licence; so the generated font is called `kuboli_font_*`.
- The OFL requires the copyright notice and the licence text with every redistribution, also of a subset: both texts are unchanged in `licenses/`, notices in `THIRD_PARTY_NOTICES.md`.

## Consequences
- Real umlauts in all texts. The built-in Montserrat 24 is switched off; Montserrat 14 stays as LVGL's default font.
- Flash: app 875,520 → 911,072 B (+35 KB) compared with the built-in ASCII Montserrat 24 (measured 2026-10-18). The built-in Montserrat 14 stays linked as LVGL's default font (about 10 KB).
- A new dependency for the pipeline: Docker with the Node image (network only when first fetching the image and the npm packages).
- More sizes or characters: change `SIZES` or `RANGE` in `tools/assets/build_fonts.sh` and generate again. English needs no further characters (Latin-1 covers it, [ADR 0005](0005-language-i18n.md)).
