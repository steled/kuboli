# ADR 0017: Schrift mit Umlauten

Status: akzeptiert (2026-10-18)

## Kontext
Die in LVGL eingebauten Montserrat-Schriften enthalten nur ASCII (0x20–0x7F) und die LVGL-Symbole. Texte wie „Bedürfnisse“, „groß“ oder „Lautstärke“ mussten deshalb als „Beduerf.“, „gross“ und „Lautstaerke“ erscheinen ([backlog.md](../backlog.md) #10). Gebraucht werden:
- Montserrat in 14 px (Admin-Info) und 24 px (Menüs, Sprechblase, Diagnose) wie bisher
- Latin-1 (ä ö ü Ä Ö Ü ß, °, ·), dazu deutsche Anführungszeichen, Halbgeviertstrich, Auslassungspunkte, €
- weiterhin die LVGL-Symbole (`LV_SYMBOL_LEFT` usw.)
- reproduzierbar und mit sauberer Quelle (CLAUDE.md Regeln 6 und 8)

## Optionen
1. **`lv_font_conv`** (offizieller LVGL-Konverter, Node.js) erzeugt C-Dateien im LVGL-Format; die Schrift liegt fertig gerastert im Flash.
2. **Tiny TTF** (in LVGL enthalten): die TTF-Datei liegt im Flash und wird zur Laufzeit gerastert. Kostet Rechenzeit und RAM für den Glyph-Cache; die Darstellung hängt vom Laufzeit-Cache ab.
3. **Eigener Konverter in Python** (z. B. mit FreeType): kein Node nötig, aber das LVGL-Schriftformat müsste nachgebaut und gepflegt werden.

## Entscheidung
Option 1:
- **Quelle:** `Montserrat-Medium.ttf` und `FontAwesome5-Solid+Brands+Regular.woff` aus `scripts/built_in_font/` von LVGL 9.5.0 (seit 9.6.0 unter `scripts/generators/built_in_font/`, gleiche SHA-256). Das sind dieselben Dateien, aus denen LVGL seine eingebauten Schriften erzeugt. Das LVGL-Archiv ist im Simulator per Commit und SHA-256 gepinnt; das Skript prüft zusätzlich die SHA-256 beider Schriftdateien. Es liegen keine Schrift-Binärdateien im Repo.
- **Werkzeug:** `lv_font_conv` 1.5.3, über `tools/assets/fonts/package-lock.json` mit Integritäts-Hash gepinnt, in `node:22.23.3-alpine` (per Digest gepinnt) über Docker. Auf dem Entwicklungsrechner und in der CI ist kein Node nötig.
- **Optionen** wie bei LVGLs eingebauten Schriften: 4 bpp, unkomprimiert, schnelles Kerning-Format, dieselbe Symbolliste wie `built_in_font_gen.py`.
- **Ausgabe:** `kuboli_font_14` und `kuboli_font_24` in `firmware/components/ui/assets/`, deklariert in `ui/include/ui_fonts.h`. Die Dateien werden eingecheckt; die CI erzeugt sie neu und prüft, dass nichts abweicht (`tools/assets/build_fonts.sh LVGL_SRC --check`).
- Der Name „Font Awesome“ ist in dessen Lizenz reserviert; die erzeugte Schrift heißt deshalb `kuboli_font_*`.
- Die OFL verlangt Copyright-Hinweis und Lizenztext bei jeder Weitergabe, auch einer Teilmenge: beide Texte liegen unverändert in `licenses/`, Hinweise in `THIRD_PARTY_NOTICES.md`.

## Konsequenzen
- Echte Umlaute in allen Texten. Die eingebaute Montserrat 24 ist abgeschaltet; Montserrat 14 bleibt als LVGL-Standardschrift.
- Flash: App 875.520 → 911.072 B (+35 KB) gegenüber der eingebauten ASCII-Montserrat 24 (gemessen 2026-10-18). Die eingebaute Montserrat 14 bleibt als LVGL-Standardschrift gelinkt (rund 10 KB).
- Neue Abhängigkeit für die Pipeline: Docker mit dem Node-Image (Netz nur beim ersten Holen des Images und der npm-Pakete).
- Weitere Größen oder Zeichen: `SIZES` bzw. `RANGE` in `tools/assets/build_fonts.sh` anpassen und neu erzeugen.
