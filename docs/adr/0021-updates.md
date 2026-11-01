# ADR 0021: Firmware-Updates für Eltern

Status: Weg B umgesetzt (2026-11-01): Einspielen von der TF-Karte im Eltern-Menü, am zweiten Gerät getestet

## Kontext
- Der Nutzer fragte am 2026-10-20: „Wie werden Updates zukünftig eingespielt? Kuboli sollte dabei seinen Status behalten.“
- Ergänzung vom 2026-10-21:
  - Die Eltern spielen das Update ein, während Kinder und Kuboli schlafen.
  - Kuboli soll vom Update nichts mitbekommen.
- Anlass: Das erste Gerät geht bald an ein Kind. Danach kommt neue Firmware nur noch über die Eltern aufs Gerät.

Rahmen:
- **Kein Funk:** kein WLAN und kein Bluetooth ([ADR 0007](0007-kein-netzwerk.md)), also kein Update über das Netz.
- **Kein Secure Boot** ([ADR 0008](0008-kein-secure-boot.md)). Wer das Gerät in der Hand hat, kann ohnehin per USB flashen. Eine Signatur schützt hier vor nichts Zusätzlichem, ein Prüfwert gegen kaputte Dateien reicht.
- **Spielstand:** Er liegt in der eigenen Partition `save` bei 0x410000 ([ADR 0009](0009-persistenz-eigene-partition.md), [ADR 0018](0018-spielstand-format.md)).
  - Flashen über USB (`write-flash @flash_args`) schreibt nur Bootloader, Partitionstabelle und App und lässt `save` stehen. Das ist am Board geprüft (ADR 0009, Nachtrag).
  - Neue Felder werden angehängt; ältere Spielstände laden weiter.
- **Zeit:** Die Uhr (PCF85063) läuft auf dem Akku weiter. Den Verfall seit der letzten Speicherung rechnet Kuboli beim Start aus `last_utc` nach. Ein Neustart kostet Kuboli also keine Zeit.
- **Heutiger Stand:**
  - Updates gehen nur per USB und `esptool` auf dem PC, also nur für uns.
  - Die Partitionstabelle hat eine einzige App-Partition (`factory`, 4 MB) und keine Ausweich-App.

## Optionen

### A: Web-Flasher im Browser (USB-Kabel)
Eltern stecken Kuboli an den PC, öffnen eine Webseite und klicken auf „Aktualisieren“.

- **Technik:** [esptool-js](https://github.com/espressif/esptool-js) (Espressif, Apache-2.0) über die Web-Serial-Schnittstelle. Es unterstützt den USB-Serial/JTAG-Reset, den das ESP32-S3 nutzt.
- **Browser:** Web Serial gibt es nur in Chromium-Browsern (Chrome, Edge) und nur über HTTPS ([MDN](https://developer.mozilla.org/en-US/docs/Web/API/Web_Serial_API)). Firefox und Safari können es nicht.
- **Hosting:**
  - Eine eigene Seite mit einem Knopf bräuchte eine öffentliche HTTPS-Adresse.
  - GitHub Pages für private Repos gibt es laut Community-Auskünften nur mit einem bezahlten Plan; eine offizielle Bestätigung habe ich nicht gefunden.
  - Ein öffentliches Repo oder eine öffentliche Seite bräuchte die ausdrückliche Zustimmung des Nutzers (CLAUDE.md Regel 2).
- **Ohne eigene Seite:** Espressifs allgemeine Demo-Seite (espressif.github.io/esptool-js) flasht eine lokale Datei an eine eingetippte Adresse. Eine zusammengeführte Datei (`esptool merge-bin`) ab 0x0 endet vor `save` und ließe den Spielstand stehen.
  - Risiko: Die Seite hat einen Knopf „Erase Flash“. Der löscht auch den Spielstand.
  - Eine falsch eingetippte Adresse kann das Gerät unbrauchbar machen, bis wir es per USB retten.
- **Vorteile:** Am Gerät ändert sich nichts. Den Weg gibt es heute schon (für uns per `esptool`).
- **Nachteile:**
  - PC mit Chrome oder Edge nötig.
  - Ohne eigene, öffentliche Seite ist der Weg für Eltern fehleranfällig.
  - Das Gerät startet sofort neu, egal welche Uhrzeit ist.

### B: Update von der TF-Karte, eingespielt in der Nachtruhe
Eltern kopieren eine Datei `KUBOLI.BIN` auf die TF-Karte und stecken sie ein. Kuboli spielt sie in der nächsten Nachtruhe selbst ein.

- **Technik:** ESP-IDF-OTA mit zwei App-Partitionen ([Doku](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/system/ota.html)).
  - `esp_ota_write()` nimmt Daten aus beliebiger Quelle, hier von der Karte.
  - `esp_ota_end()` prüft das Abbild, darunter den eingebauten SHA-256-Prüfwert; eine kaputte Datei wird abgelehnt.
- **Rückfall:** Mit `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` muss sich eine neue Firmware beim ersten Start selbst bestätigen.
  - Kuboli bestätigt sie erst, wenn der Spielstand geladen ist und die Oberfläche läuft (`esp_ota_mark_app_valid_cancel_rollback()`).
  - Stürzt die neue Firmware vorher ab, startet der Bootloader wieder die alte. Kuboli bleibt also auch bei einem missglückten Update benutzbar.
- **Ablauf:**
  1. Beim Einstecken der Karte (oder beim Start) prüft Kuboli die Datei:
     - Projektname „kuboli“ und Chip ESP32-S3 (`esp_app_desc`),
     - Version neuer als die laufende,
     - Größe passt in die Partition.
  2. Ist die Datei gültig, merkt sich Kuboli das Update und wartet. Am Gerät ist nichts zu sehen; die Eltern sehen es im Eltern-Menü („Update bereit: v1.2.0“).
  3. In der Nachtruhe, bei dunklem Bildschirm und mit USB oder mindestens 50 % Akku:
     - Spielstand speichern,
     - die neue Firmware in die freie App-Partition schreiben (etwa 1,2 MB, geschätzt unter einer Minute),
     - einen Merker „leiser Start“ im RTC-Speicher setzen und neu starten.
  4. Die neue Firmware startet mit dunklem Bildschirm, ohne Begrüßung und ohne Ton. Kuboli schläft weiter; er hat nichts gemerkt.
  5. Danach benennt Kuboli die Datei um (`KUBOLI.OK`), damit sie nicht noch einmal eingespielt wird. Im Eltern-Menü steht „Update auf v1.2.0 eingespielt“.
  6. Schlägt etwas fehl, läuft die alte Firmware weiter, und im Eltern-Menü steht der Grund.
- **Einmalige Umstellung per USB:** Die neue Partitionstabelle muss einmal per USB aufgespielt werden:
  - `otadata` bei 0xD000 (8 KB); dafür schrumpft NVS von 24 auf 16 KB wie in Espressifs Standardtabelle mit zwei OTA-Fächern. Kuboli nutzt NVS nicht, kein Funk.
  - `ota_0` bei 0x10000 (4 MB, genau dort, wo heute `factory` liegt),
  - `save` und `coredump` bleiben, wo sie sind,
  - `ota_1` bei 0x440000 (4 MB).

  Der Spielstand bleibt dabei stehen. Danach sind noch etwa 7,7 MB frei, zum Beispiel für ein Sprachmodell in Phase 13.
- **Vorteile:**
  - Kein PC-Browser nötig, nur ein Kartenleser.
  - Das Update passiert genau dann, wenn alle schlafen.
  - Ein missglücktes Update fällt auf die alte Firmware zurück.
- **Nachteile:**
  - Mehr Code in der Firmware, vor allem die Prüfung der Datei und der Ablauf in der Nacht.
  - Ein Kartenleser am PC ist nötig.
  - Die Karte ist für Kinder erreichbar. Herausziehen schadet nicht: Ohne Karte gibt es kein Update, und mitten im Schreiben greift der Rückfall.

### C: Wir spielen Updates selbst ein
Das Gerät kommt zu uns, oder wir kommen mit dem Laptop vorbei. Das ist der heutige Weg, ohne neuen Code. Er bleibt in jedem Fall als Rettungsweg.

## Empfehlung
**B als Weg für die Eltern, C als Rettungsweg.** A erst, wenn es eine öffentliche Seite geben soll; das entscheidet der Nutzer.

B erfüllt die Wünsche des Nutzers am direktesten:
- Das Update kommt in der Nachtruhe.
- Kuboli merkt nichts davon.
- Der Spielstand bleibt.
- Ein Fehlschlag schadet nicht.

## Gilt für jeden Weg: Kuboli merkt nichts
- **Leiser Start:** Startet Kuboli in der Nachtruhe oder mit dem Merker „leiser Start“ neu, bleibt der Bildschirm dunkel. Es gibt keine Begrüßung und keinen Ton, und Kuboli schläft weiter. Das gilt auch für ein Flashen per USB in der Nacht.
- **Spielstand:** Jede neue Firmware muss jeden früher ausgelieferten Spielstand laden.

## Ergänzung des Nutzers (IDEAS.md, 2026-10-29)
- „Via SD-Karte und Neustart, mit Anzeige der aktuellen Firmware und Auswahl der neuen Firmware.“
- Das heißt: Die Eltern sehen im Eltern-Menü die laufende Version und wählen eine Datei von der Karte; Kuboli spielt sie dann ein.
- Offen für die Umsetzung: Zusammenspiel mit dem Einspielen in der Nachtruhe. Mögliche Lösung: Die Eltern wählen am Tag, eingespielt wird in der Nacht. Zu klären mit dem Nutzer, bevor B umgesetzt wird.

## Testplan (vor dem Code)
- **Alte Spielstände (Host):**
  - Zu jeder ausgelieferten Version liegt ein Beispiel-Spielstand als Datei im Repo (`tests/fixtures/saves/`).
  - Er ist kein Abzug eines Geräts. Ein Host-Programm erzeugt ihn mit dem Speichercode genau dieser Version, mit festen Beispielwerten und ohne PIN (Nutzer, 2026-10-23: „Wieso kommen Spielstände ins Repo?“).
  - Jede neue Firmware lädt alle diese Dateien mit unveränderten Werten.
  - Der Test läuft in der CI, damit kein Update einen alten Spielstand verwirft. Die heutigen Tests bauen ältere Formate im Testcode nach. Eine eingefrorene Datei fängt zusätzlich Fehler, bei denen sich Schreib- und Lesecode gemeinsam ändern und der Testcode mitwandert.
- **Prüfsumme der Firmware** (Frage des Nutzers, 2026-10-23: „Sollen wir noch einen CRC-Check einbauen?“):
  - Jedes ESP-IDF-Abbild trägt schon eine Prüfsumme und einen SHA-256-Wert über das ganze Abbild ([Doku](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/system/app_image_format.html)). `esptool image-info` meldet für `kuboli.bin` „Checksum valid, Validation hash valid“.
  - Keine der Optionen, die die Prüfung beim Start überspringen (`BOOTLOADER_SKIP_VALIDATE_*`), ist gesetzt.
  - Beim Update prüft `esp_ota_end()` das geschriebene Abbild, bevor umgeschaltet wird. Ein eigener CRC brächte nichts dazu; stattdessen wird die vorhandene Prüfung getestet:
    - Host: Eine Updatedatei mit einem gekippten Byte, abgeschnitten oder mit falschem Hash wird abgelehnt, die alte Firmware bleibt aktiv.
    - Board (zweites Gerät): dasselbe mit echten Dateien auf der Karte.
- **Updatedatei (Host):** Die Prüfung lehnt ab:
  - falschen Projektnamen,
  - fremden Chip,
  - gleiche oder ältere Version,
  - zu große Datei,
  - abgeschnittene Datei.

  Eine gültige Datei nimmt sie an.
- **Ablauf (Simulator):**
  - Update bereit: Nachts mit dunklem Bildschirm wird eingespielt.
  - Nicht eingespielt wird tagsüber, bei hellem Bildschirm, bei wenig Akku ohne USB oder während ein Spiel oder Menü offen ist.
- **Leiser Start (Simulator):**
  - Neustart in der Nachtruhe mit gespeichertem Stand: Bildschirm bleibt dunkel, keine Begrüßung, keine Töne.
  - Kuboli schläft; die Werte sind gleich denen ohne Neustart.
- **Board, am zweiten Gerät:**
  - Update von der Karte in der Nacht (Uhr vorgestellt).
  - Absichtlich kaputte Firmware: Kuboli fällt auf die alte zurück.
  - Karte mitten im Schreiben gezogen.
  - Strom weg mitten im Schreiben.
  - Spielstand danach unverändert.

## Entscheidung (Nutzer, 2026-10-23)
- **Weg B:** Update von der TF-Karte. C bleibt als Rettungsweg, A entfällt.
- **Keine Bedienung während des Updates** („sicherstellen, dass während des Updates keine Interaktion stattfindet“):
  - Während des Schreibens (etwa eine Minute) nimmt Kuboli keine Eingaben an. Touch, Tasten, Hochheben und Kippen werden ignoriert; der Bildschirm bleibt dunkel.
  - Eine Taste in dieser Zeit weckt Kuboli nicht. Erst nach dem leisen Neustart reagiert Kuboli wieder wie in der Nachtruhe.
  - Das Update startet nur in der Nachtruhe, wenn der Bildschirm dunkel ist und nichts offen ist (kein Menü, kein Spiel, kein Wecker).
  - Testfälle dazu: Tippen, Tasten und Hochheben während des Schreibens bleiben ohne Wirkung; danach ist alles wie vorher.

## Umstellung per USB (2026-10-23, Nutzer: „die Umstellung können wir jetzt machen“)
- **Tabelle** (`firmware/partitions.csv`):
  - `nvs` 0x9000 (16 KB),
  - `otadata` 0xD000 (8 KB),
  - `ota_0` 0x10000 (4 MB),
  - `save` 0x410000 (8 KB, unverändert),
  - `coredump` 0x420000 (128 KB, unverändert),
  - `ota_1` 0x440000 (4 MB).

  Frei bleiben 0xF000–0x10000 und ab 0x840000 rund 7,7 MB.
- **Bootloader:** `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`. Der Bootloader lässt sich nur per USB tauschen, deshalb ist das schon jetzt an.
  - Die Firmware bestätigt sich nach dem Laden des Spielstands und dem Start der Oberfläche (`esp_ota_mark_app_valid_cancel_rollback()`, Log „game started (app ota_0, confirm: ESP_OK)“).
  - Anti-Rollback bleibt aus, weil es eFuses brennt.
- **Prüfung** `tools/check-partitions.py` läuft bei jedem Firmware-Build, lokal und in der CI. Sie prüft:
  - `save` bleibt bei 0x410000 mit 8 KB.
  - Zwei gleich große App-Fächer und kein `factory`.
  - 8 KB `otadata`.
  - Keine Überlappung, alles innerhalb von 16 MB.
  - Die App lässt mindestens 512 KB Luft im Fach.
  - Rückfall an, Anti-Rollback aus.
  - `flash_args` setzt `otadata` zurück.

  Sie hat die erste, überlappende Fassung der Tabelle (`otadata` bei 0xF000) selbst erkannt.
- **Board (erstes Gerät):**
  - Vorher den ganzen Flash gesichert (`~/kuboli-backup/kuboli-before-ota-2026-10-23.bin`, SHA-256 5a6215e9…b7a8).
  - Danach startet Kuboli aus `ota_0`, und der Spielstand ist geladen (`persist: load: ok`, Folgenummer 132).
- **Alte Spielstände:** Der Test ist umgesetzt (2026-10-23).
  - `tests/save_sample.c` enthält das Beispiel.
  - `make -C tests fixture VERSION=v0.9.0` friert die Datei ein.
  - `test_save_fixtures` prüft die Werte und dass die alten Bytes beim erneuten Speichern gleich bleiben.
  - Gegenprobe: zwei Felder in Schreib- und Lesecode vertauscht. Nur dieser Test schlägt an, die Rundlauf-Tests nicht.
- ~~Offen für die Umsetzung von B: der Rückfall-Test mit kaputter Firmware am zweiten Gerät.~~ Erledigt 2026-11-01, siehe unten.

## Entscheidungen zur Umsetzung (Nutzer, 2026-11-01)
- **Auswahl im Eltern-Menü:** Die Eltern sehen die laufende Version und die Firmware-Dateien auf der Karte (`*.BIN` im Hauptverzeichnis, je mit Version oder dem Grund, warum sie nicht passt) und wählen eine aus.
- **Zeitpunkt wählen die Eltern:** nach der Auswahl „Heute Nacht“ (eingespielt in der nächsten Nachtruhe bei dunklem Bildschirm, wie oben) oder „Jetzt“ (Bildschirm dunkel, etwa eine Minute, dann leiser Neustart; Kuboli zeigt danach den dunklen Bildschirm, eine Taste weckt ihn wie sonst).
- **Nur neuere Versionen:** Gleiche und ältere werden abgelehnt. Zurück geht es per USB (Weg C).
- **Board-Test** mit einer TF-Karte im zweiten Gerät.
- Dateinamen: Die Firmware nutzt FAT ohne lange Dateinamen, also 8.3-Namen (z. B. `KUBOLI.BIN`, `V0_11_0.BIN`).
- **Sofort kopieren** (Frage des Nutzers: „Muss die Karte die ganze Zeit drin bleiben?“): Nach der Wahl kopiert Kuboli die Datei gleich in das freie App-Fach („Wird vorbereitet … NN %“, etwa eine Minute), dann darf die Karte raus. Bei „Jetzt“ wird danach umgeschaltet und leise neu gestartet; bei „Heute Nacht“ merkt sich das Gerät die Version, auch über einen Neustart, und schaltet in der Nacht nur noch um (Sekunden). „Nicht einspielen“ vergisst den Merker.
- **Ort im Menü** (Nutzer): Der Knopf „PIN“ auf Seite 1 wird zum Zahnrad „Gerät“: laufende Version, Stand des Updates, „Update …“ und die PIN.

## Board-Test am zweiten Gerät (2026-11-01)
- **Datei gleicher Version** (`GLEICH.BIN`): als „nicht neuer“ abgelehnt.
- **Beschädigte Datei** (`KAPUTT.BIN`, ein Byte in der Mitte gekippt): Der Kopf passt, beim Kopieren schlägt die Prüfsumme fehl („Checksum failed“). Kuboli meldet „Kopieren fehlgeschlagen: Datei beschädigt“ und schaltet nicht um.
- **„Jetzt“ mit v0.10.1:** in etwa 7 s nach `ota_1` kopiert, umgeschaltet, Neustart. Der Bildschirm bleibt dunkel, der Spielstand ist unverändert, die neue Firmware bestätigt sich, der Hardware-Selbsttest besteht. Das Menü meldet „Update auf v0.10.1 eingespielt“.
- **„Heute Nacht“:** kopiert, dann Neustart per USB. Der Merker überlebt („Heute Nacht: v0.10.1. Die Karte darf raus.“). Karte gezogen. In der Nachtruhe schloss sich das Menü nach 2 min, der Bildschirm wurde dunkel, gut eine Sekunde später schaltete Kuboli um.
- **Rückfall:** Eine Test-Firmware v0.10.2, die vor der Bestätigung abstürzt (`abort()`), wurde kopiert und eingeschaltet. Nach dem Absturz startete der Bootloader von selbst wieder v0.10.1; das Menü meldet „Update auf v0.10.2 fehlgeschlagen, v0.10.1 läuft weiter“. Spielstand unverändert.
- Fix dabei: Die Erfolgsmeldung stand auf der Update-Seite in Rot wie ein Fehler (Fortschritt startete auf „fehlgeschlagen“).
- Nicht getestet: Strom weg mitten im Kopieren. Dabei bleibt das Boot-Fach unverändert, denn umgeschaltet wird erst nach vollständigem Kopieren und Prüfen.
