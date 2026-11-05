# ADR 0005: UI-Sprache und i18n

Status: akzeptiert (2026-10-09)

## Kontext
Symbolbasierte UI, wenige Texte.

## Optionen
Nur Deutsch oder i18n-Tabelle

## Entscheidung
Texte Deutsch, über eine i18n-Tabelle für Englisch vorbereitet. Dokumentation Deutsch, README zweisprachig DE/EN (README.md, README.en.md).

## Konsequenzen
Code, Bezeichner und Code-Kommentare bleiben Englisch.

## Nachtrag 2026-11-05: die Texttabelle wird gebaut
Bis hierhin standen die Texte verstreut im Code (~200 Stück in `ui/*.c`, dazu Update-Meldungen in `fwupdate.c` und `main/update.c`). Erster Schritt zur englischen Variante (Nutzer): alle an eine Stelle, noch ohne Übersetzung und ohne Umschalter.
- **Eigene Komponente `texts`** (`firmware/components/texts/`, ohne ESP-IDF-Abhängigkeit): `texts.def` hält je Text eine Zeile `TXT(TXT_…, "Deutsch")`; daraus entstehen die Aufzählung `txt_t` und die Tabelle. Der Code ruft `txt(TXT_…)` auf, ein Tippfehler im Namen fällt beim Kompilieren auf. Eigene Komponente, weil `ui` von `fwupdate` abhängt und beide Texte brauchen. Eine zweite Sprache wird eine weitere Spalte in `texts.def`.
- **Regeln:** Platzhalter bleiben in jeder Sprache dieselben, in derselben Reihenfolge (ein Test vergleicht sie, sobald es eine zweite Spalte gibt); Einzahl und Mehrzahl sind zwei Texte; Tabellen im Code (Menüeinträge, Wochentage) halten `txt_t` statt Zeichenketten.
- **Nicht übersetzt:** Admin-Seite und Diagnosebildschirm (`firmware/main`, nur für die Entwicklung), Konsole und USB-Befehle.
- **Wächter:** `tools/check-texts.py` findet Text-Literale in `ui/*.c`, `fwupdate.c` und `main/update.c` außerhalb der Tabelle; Trace- und Log-Zeilen sowie mit dem Kommentar „not shown“ markierte Namen zählen nicht. Tests mit Gegenproben in `tools/tests/test-check-texts.sh` (Host-Test-Job). Während des Umzugs stehen noch nicht umgezogene Dateien auf einer Liste im Skript, die am Ende leer ist.
- **Nachweis, dass sich nichts ändert:** Die Simulator-Bilder bleiben pixelgleich; die Simulator-Tests erwarten weiter die deutschen Texte.
- Verworfen: gettext-artige Schlüssel (der deutsche Satz als Schlüssel): Tippfehler fallen erst zur Laufzeit auf, Textvergleiche zur Laufzeit.

## Nachtrag 2026-11-05 (2): englische Spalte
- `texts.def` hat je Text eine deutsche und eine englische Spalte (`TXT(id, de, en)`); `txt_set_lang()` schaltet um, Standard Deutsch. Noch ohne Wahl im Eltern-Menü.
- **Test** `tests/test_texts.c`: jede Sprache hat jeden Text (nicht leer), mit denselben Platzhaltern in derselben Reihenfolge; Gegenproben (vertauschte Platzhalter, leerer Text) schlagen an.
- **Simulator auf Englisch:** `kuboli_sim --test --lang en` lässt alle Tests auf Englisch laufen (ohne Bildvergleich). Die Suchfunktionen der Tests übersetzen deutsche Texte aus der Tabelle, so erreichen die Tests auch tiefe Seiten. Gefunden und behoben: der Wochentag „We“ im Sternetagebuch brach um (Breite jetzt mindestens 40 px statt genau 40). Übrig bleiben nur Tests, die zusammengesetzte deutsche Texte erwarten (z. B. „Falsche PIN. Noch 2 Versuche.“); Layout-Prüfungen schlagen auf Englisch nicht an.
- Übersetzung: kindgerecht und kurz; Zahlen mit Ordinalzahl umformuliert („Heute ist mein 3. Geburtstag!“ → „It's my birthday! I'm 3 today!“).
- Kosten: App +3 KB (1.630.976 B), statisches RAM unverändert (die Tabellen liegen im Flash).

## Nachtrag 2026-11-05 (3): Sprachwahl im Eltern-Menü
- **Wo (Nutzer, Variante A, „DE und EN reicht“):** Seite „Gerät“, Zeile „Sprache“ mit den Knöpfen „DE“ und „EN“ unter „Update …“; die gewählte farbig, die andere grau. Damit sie auch mit vorgemerktem Update passt, steht der PIN-Hinweis jetzt in der kleinen Schrift auf einer Zeile (Nutzer: passt).
- **Wirkung:** sofort, und sofort gespeichert wie die PIN. Das Menü wird in der neuen Sprache neu aufgebaut und öffnet wieder auf „Gerät“; noch nicht gespeicherte Änderungen auf den ersten beiden Seiten (Uhr, Nachtruhe, Ton) gehen dabei verloren.
- **Gespeichert** im bisher reservierten Byte 121 des Spielstands ([ADR 0018](0018-spielstand-format.md)): alte Spielstände (dort 0) starten deutsch; ein unbekannter Wert gilt als Deutsch statt den Spielstand zu verwerfen, damit eine spätere dritte Sprache nach einem Zurückspielen keine Spielstände kostet. Ältere Firmware ignoriert das Byte.
- **Tests:** `tests/test_save.c` (Hin und zurück, alte Spielstände deutsch, unbekannter Wert deutsch; Gegenproben schlagen an), Simulator `test_language.c` (Umschalten hin und zurück, Menü auf Englisch, Kuboli spricht Englisch, gespeichert; gleiche Sprache noch einmal speichert nichts; Start mit gespeichertem Englisch). Der Simulator-Lauf `--lang en` gilt auch für die Start-Einstellungen.
