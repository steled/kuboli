# Werks-Firmware sichern und wiederherstellen

Gilt für das Waveshare ESP32-S3-Touch-AMOLED-2.16 (16 MB Flash). Das Image ist urheberrechtlich geschützt (Waveshare) und liegt **nie** im Repo.

## Referenz
- Image: `factory-flash-1.bin`, 16.777.216 Bytes, gesichert am 2026-10-16
- SHA-256: `0f1dafad34e60825d421c546d8d0b111fa5807206073ff1ddb959aff4cee6b8b`
- Ablage: außerhalb des Repos auf dem Entwicklungsrechner, plus eine Kopie an zweitem Ort
- Werkzeug: `esptool` v5.4.0 in einem venv außerhalb des Repos
- Chip-Zustand beim Sichern: Secure Boot und Flash-Verschlüsselung aus, Key-Blöcke leer (`esptool get-security-info`). Nur unter dieser Voraussetzung gilt die Anleitung unten.

Ersatzquelle, falls die eigene Sicherung verloren geht: Waveshares Recovery-Image (siehe [factory-firmware.md](factory-firmware.md)). Es ist bis auf NVS und otadata identisch, bootet aber in die `factory`-App statt in xiaozhi.

## Vorbereitung
```
python3 -m venv ~/.venvs/esptool
~/.venvs/esptool/bin/pip install esptool==5.4.0
```
Board per usbipd in WSL einbinden (siehe [toolchain.md](toolchain.md)), Port meist `/dev/ttyACM0`.

## Sichern (nur lesend)
```
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 read-flash 0 ALL factory-flash-1.bin
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 read-flash 0 ALL factory-flash-2.bin
sha256sum factory-flash-*.bin    # beide Werte müssen gleich sein
```
Dauer je Lesevorgang etwa 2 Minuten.

## Wiederherstellen (überschreibt den gesamten Flash)
```
sha256sum factory-flash-1.bin    # muss dem Referenzwert entsprechen
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 write-flash \
    --flash-mode keep --flash-freq keep --flash-size keep 0 factory-flash-1.bin
```
`keep` verhindert, dass esptool den Bootloader-Header des Images verändert. esptool prüft nach dem Schreiben selbst den Hash („Hash of data verified.“), Dauer etwa 80 Sekunden. Zusätzlich gegenprüfen:
```
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 read-flash 0 ALL verify.bin
cmp verify.bin factory-flash-1.bin
```
Reagiert das Board nicht: BOOT halten, RESET drücken, BOOT loslassen (Bootloader-Modus), ggf. `usbipd attach` wiederholen.

## Getestet
2026-10-16: Image zurückgeschrieben, Hash von esptool bestätigt, erneut ausgelesen, Byte für Byte identisch mit der Sicherung. Board startet danach wie gewohnt.
