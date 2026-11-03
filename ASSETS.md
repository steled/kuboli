# Assets

Protokoll aller Assets (Quelle, Lizenz).

| Datei | Quelle | Lizenz |
|---|---|---|
| branding/*.svg, branding/drafts/*.svg | selbst gezeichnet (steled mit Claude), Vektorformen | CC BY 4.0 |
| assets/icons/*.svg (Apfel, Ball, Blitz, Tropfen, Mond, Seife, Stern, Herz, Zahnbürste, Partyhut, Wecker, Sanduhr, Hexenhut in vier Lagen, Fledermaus, Zipfelmütze in vier Lagen, Bischofsmütze in vier Lagen, Stiefel mit Fellrand, Mandarine, Schokolade, Geschenk mit Schleife, Silvester-Partyhut in vier Lagen, Feuerwerk, Hasenohren in vier Lagen, Osterei mit Zickzack und Punkten, Glitzerstern) | selbst gezeichnet (Claude für steled, 2026-10-17; Zahnbürste, Partyhut, Wecker und Sanduhr 2026-10-19; Halloween 2026-10-31, Nikolaus und Weihnachten 2026-11-01, Silvester und Ostern 2026-11-02, Bischofsmütze und Stiefel 2026-11-02, Glitzerstern 2026-11-03, je nach Mockup des Nutzers), einfache Vektorformen | CC BY 4.0 |
| firmware/components/ui/assets/icon_*.c | daraus erzeugt mit tools/assets/build_icons.py (cairosvg + LVGLImage.py aus LVGL 9.5.0) | CC BY 4.0 |
| firmware/components/ui/assets/kuboli_font_14.c, kuboli_font_24.c | erzeugt mit tools/assets/build_fonts.sh (lv_font_conv 1.5.3) aus `Montserrat-Medium.ttf` (The Montserrat Project Authors, https://github.com/JulietaUla/Montserrat) und `FontAwesome5-Solid+Brands+Regular.woff` (Fonticons, Inc.), beide aus `scripts/built_in_font/` von LVGL 9.5.0 (seit 9.6.0 `scripts/generators/built_in_font/`, unverändert), SHA-256 im Skript geprüft ([ADR 0017](docs/adr/0017-schrift-pipeline.md)) | SIL OFL 1.1 ([licenses/OFL-Montserrat.txt](licenses/OFL-Montserrat.txt), [licenses/LICENSE-FontAwesome5.txt](licenses/LICENSE-FontAwesome5.txt)) |
| docs/images/kuboli-*.png | Bildschirmfotos aus dem PC-Simulator (`kuboli_sim --scenes`), verkleinert mit tools/assets/readme_shots.py; zeigen die eigenen Grafiken und die Schriften oben | CC BY 4.0 (Schriften darin SIL OFL 1.1) |
