# Assets

Log of all assets (source, licence).

| File | Source | Licence |
|---|---|---|
| branding/*.svg, branding/drafts/*.svg | drawn by ourselves (steled with Claude), vector shapes | CC BY 4.0 |
| assets/icons/*.svg (apple, ball, lightning bolt, drop, moon, soap, star, heart, toothbrush, party hat, alarm clock, hourglass, witch's hat in four layers, bat, Santa hat in four layers, bishop's mitre in four layers, boot with a fur trim, tangerine, chocolate, present with a bow, New Year's party hat in four layers, firework, bunny ears in four layers, Easter egg with zigzags and dots, sparkle, microphone) | drawn by ourselves (Claude for steled, 2026-10-17; toothbrush, party hat, alarm clock and hourglass 2026-10-19; Halloween 2026-10-31, St Nicholas and Christmas 2026-11-01, New Year's Eve and Easter 2026-11-02, bishop's mitre and boots 2026-11-02, sparkle 2026-11-03, each after the user's mockup; microphone 2026-12-12 for the voice trial), simple vector shapes | CC BY 4.0 |
| firmware/components/ui/assets/icon_*.c | generated from them with tools/assets/build_icons.py (cairosvg + LVGLImage.py from LVGL 9.5.0) | CC BY 4.0 |
| firmware/components/ui/assets/kuboli_font_14.c, kuboli_font_24.c | generated with tools/assets/build_fonts.sh (lv_font_conv 1.5.3) from `Montserrat-Medium.ttf` (The Montserrat Project Authors, https://github.com/JulietaUla/Montserrat) and `FontAwesome5-Solid+Brands+Regular.woff` (Fonticons, Inc.), both from `scripts/built_in_font/` of LVGL 9.5.0 (since 9.6.0 `scripts/generators/built_in_font/`, unchanged), SHA-256 checked in the script ([ADR 0017](docs/adr/0017-font-pipeline.md)) | SIL OFL 1.1 ([licenses/OFL-Montserrat.txt](licenses/OFL-Montserrat.txt), [licenses/LICENSE-FontAwesome5.txt](licenses/LICENSE-FontAwesome5.txt)) |
| docs/images/kuboli-*.png | screenshots from the PC simulator (`kuboli_sim --scenes`), scaled down with tools/assets/readme_shots.py; they show our own graphics and the fonts above | CC BY 4.0 (the fonts in them SIL OFL 1.1) |
