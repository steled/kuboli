# Kuboli übergeben

[English](handover.md) · **Deutsch**

Eine Checkliste für die Übergabe eines Geräts an ein Kind. Den Alltag mit Kuboli beschreibt der Eltern-Teil im [Vorlesetext](read-aloud.de.md). Kuboli auf ein neues Board bringen: [install.de.md](install.de.md).

## Vor der Übergabe (Entwickler)
1. **Firmware:** Eine getaggte Version aufspielen, nicht einen beliebigen Zwischenstand.
   - Nach dem Taggen frisch bauen (`rm -rf firmware/build`, dann `tools/build.sh`). ESP-IDF liest die Version nur beim Konfigurieren; ein zwischengespeicherter Build trägt sonst noch den Commit-Hash.
   - Vor dem Flashen prüfen: `esptool image-info firmware/build/kuboli.bin` zeigt „App version: v…“.
   - Die Version steht im Start-Log und auf der Geräteseite im Eltern-Menü.
   - Zu jeder ausgelieferten Version gibt es einen eingefrorenen Beispiel-Spielstand (`tests/fixtures/saves/`, [ADR 0021](adr/0021-updates.md)). So lädt jede spätere Firmware den Spielstand des Kindes.
2. **Speicheraufteilung mit zwei App-Fächern:** Sie ist Voraussetzung für spätere Updates von der TF-Karte ([ADR 0021](adr/0021-updates.md)). Prüfen: Im Start-Log steht „app ota_0“ oder „app ota_1“.
3. **Sicherung:** Den ganzen Flash auf dem PC sichern (`esptool read-flash 0 0x1000000 …`, nicht ins Repo).
4. **microSD-Karte herausnehmen.** Kuboli braucht sie im Alltag nicht, und eine herausgezogene Karte ist ein Kleinteil. Für ein Update stecken die Eltern sie später kurz ein.
5. **Voll laden,** bis Kuboli „Das Kabel darf ab.“ sagt.

## Einstellungen im Eltern-Menü
Das Eltern-Menü öffnet sich, wenn man drei Sekunden lang auf die Leiste mit den Symbolen oben drückt.

1. **Uhr und Datum** stellen, **Sommerzeit automatisch** anlassen (Deutschland).
2. **Nachtruhe** an den Alltag des Kindes anpassen (Standard 19:30 bis 7:00 Uhr). In der Nachtruhe schläft Kuboli, es gibt keine Töne, und Spiele gehen nicht.
3. **Lautstärke** einstellen.
4. **Sprache** (Seite 1, Zahnrad „Gerät“): „DE“ oder „EN“. Gilt sofort und bleibt gespeichert.
5. **PIN** (Seite 1, Zahnrad „Gerät“), wenn das Kind das Eltern-Menü nicht öffnen soll.
   - Eine PIN wählen, die das Kind nicht errät.
   - Vergessen: Kuboli per USB an einen PC mit dem Projekt hängen und `tools/pin-reset.py` ausführen.
6. **Neues Kuboli** (Seite 2): Damit beginnt das Kind mit einem frischen Kuboli im Geschenkpaket und packt es selbst aus. Die Einstellungen bleiben dabei erhalten. Ohne diesen Schritt übernimmt das Kind das Kuboli aus der Testphase.

## Nachtlicht
- Die rechte Taste oben am Gerät schaltet Mond und Sterne ein, in der Nachtruhe und auch am Tag (dann schläft Kuboli dabei): schwach, mittel, hell, aus. Nach 30 Minuten dunkelt es von selbst aus.
- Am Board testen, welche Stufe im Kinderzimmer passt.

## Dem Kind zeigen
- Den [Vorlesetext](read-aloud.de.md) gemeinsam lesen; die [Kinderseite](kids.de.md) kann neben Kuboli liegen.
- Einmal zusammen füttern, waschen und ein Spiel spielen.
- Sagen, dass Kuboli nicht sterben kann und sich auch über Pausen freut.
- Ein Ritual für Kita oder Schule vereinbaren: morgens Kuboli füttern, dann schlafen legen (Mond). Schlafend ist er nicht traurig, und der Stern bleibt sicher; er schläft, bis er geweckt wird (Taste und Mond, oder sanft schütteln).

## Sicherheit
- **Akku (LiPo):** nicht unbeaufsichtigt laden, nicht beschädigen oder quetschen, nicht in der Wärme liegen lassen.
- Kein Funk: Kuboli hat weder WLAN noch Bluetooth, und das Mikrofon ist aus.

## Wenn etwas ist
- **Uhr falsch** (nach leerem Akku): im Eltern-Menü neu stellen.
- **Kuboli reagiert nicht:** die PWR-Taste lange drücken. Nach 4 Sekunden schaltet Kuboli aus, ein kurzer Druck startet es wieder. Der Spielstand bleibt.
- **Updates:** Firmware-Datei (`*.BIN`) in den Hauptordner der TF-Karte legen, Karte einstecken, im Eltern-Menü unter „Gerät“ → „Update …“ wählen, dann „Jetzt“ oder „Heute Nacht“. Kuboli behält dabei seinen Spielstand ([ADR 0021](adr/0021-updates.md)).
