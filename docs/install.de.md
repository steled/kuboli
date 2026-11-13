# Kuboli installieren

[English](install.md) · **Deutsch**

Diese Anleitung ist für Eltern ohne Programmiererfahrung. Kuboli kommt einmal auf das Board, im Browser, ohne ein Programm zu installieren. Das dauert etwa 15 Minuten. Spätere Updates kommen über die TF-Karte im Eltern-Menü (siehe [Wenn etwas ist](handover.de.md#wenn-etwas-ist)).

## Was du brauchst
- Das Board **Waveshare ESP32-S3-Touch-AMOLED-2.16** ([Produktseite](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)).
- Ein **USB-C-Kabel, das Daten überträgt** (manche Ladekabel können nur Strom; wenn das Board unten nicht erscheint, ein anderes Kabel probieren).
- Einen Computer mit **Chrome, Edge oder Opera** (Windows, macOS oder Linux). Firefox und Safari können nicht mit dem Board sprechen.

**Gut zu wissen:** Kuboli ersetzt die Software, mit der das Board geliefert wurde (einen Sprachassistenten, der Audio an einen Cloud-Dienst schickt). Wie sie zurückkommt, steht am Ende.

## 1. Kuboli herunterladen
1. Das [neueste Release](https://github.com/steled/kuboli/releases/latest) öffnen.
2. Unter „Assets“ **`kuboli-full.bin`** herunterladen (etwa 1,7 MB).

*Optional, für Sorgfältige:* Die Datei `SHA256SUMS` im selben Release nennt die Prüfsumme der Datei. Unter Windows zeigt sie `certutil -hashfile kuboli-full.bin SHA256`, unter macOS und Linux `shasum -a 256 kuboli-full.bin`. Beide müssen gleich sein.

## 2. Board verbinden
1. Das Board mit dem USB-C-Kabel an den Computer stecken.
2. **[espressif.github.io/esptool-js](https://espressif.github.io/esptool-js/)** öffnen, die offizielle Flash-Seite von Espressif (Espressif stellt den Chip auf dem Board her).
3. „Baudrate“ auf **921600** lassen und **Connect** klicken.
4. Der Browser fragt nach dem Gerät: das mit dem Namen **„USB JTAG/serial debug unit“** wählen (unter Windows mit einer COM-Nummer) und „Verbinden“ klicken.
5. Die Seite zeigt jetzt „Connected to device: ESP32-S3 …“.

Erscheint das Board nicht in der Liste: Kabel abziehen, die **BOOT-Taste** (an der Oberkante des Boards) **gedrückt halten**, Kabel wieder einstecken, BOOT loslassen und noch einmal versuchen.

## 3. Installieren
**Beim ersten Mal** (das Board hat noch seine Original-Software):
1. **Erase Flash** klicken und bestätigen. Das löscht die Original-Software vollständig und kann bis zu einer Minute dauern.
2. Unter „Program“ **Add File** klicken, falls noch keine Zeile da ist.
3. In der Zeile **Flash Address** auf **`0x0`** setzen. Die Seite schlägt `0x1000` vor; das ist für dieses Board falsch, und Kuboli würde nicht starten.
4. Als Datei `kuboli-full.bin` wählen.
5. „Flash Mode“, „Flash Frequency“ und „Flash Size“ auf **keep** lassen; das Kästchen **„Erase all“ leer** lassen.
6. **Program** klicken. Unten läuft „Writing at …“ bis 100 % (etwa 10 bis 30 Sekunden). Das Kabel währenddessen nicht abziehen. Am Ende steht **„Hash of data verified.“**: Dann ist alles richtig angekommen, und das Board startet von selbst neu.
7. **Disconnect** klicken.

**Später noch einmal installieren** (z. B. um ein Gerät zu reparieren): genauso, aber **ohne „Erase Flash“** (und „Erase all“ leer lassen). Kuboli behält dann seinen Spielstand: Die Datei endet vor der Stelle, an der Kuboli ihn aufbewahrt. „Erase Flash“ würde mit einem ganz neuen Kuboli beginnen.

## 4. Der erste Start
1. Bleibt der Bildschirm dunkel: die **PWR**-Taste etwa 4 Sekunden halten, bis das Board aus ist, dann kurz drücken.
2. Kuboli startet in einem Geschenk. Bevor dein Kind es auspackt, im Eltern-Menü die Uhr stellen: die Leiste mit den Symbolen oben drei Sekunden gedrückt halten.
3. Die [Übergabe-Checkliste](handover.de.md) und der [Vorlesetext](read-aloud.de.md) erklären den Rest.

## Die Original-Software zurückholen
Waveshare stellt ein Wiederherstellungs-Image der Board-Software bereit: [`ESP32-S3-Touch-AMOLED-2.16-FactoryOnly-260318.bin`](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16/tree/main/firmware) (etwa 15 MB). Es wird genauso installiert: verbinden, **Erase Flash**, die Datei an Adresse **`0x0`**, **Program**. Das Board startet danach Waveshares Demo-App (nicht den Sprachassistenten, mit dem es geliefert wurde). Kuboli und sein Spielstand sind danach weg.

## Wenn es nicht klappt
- **Kein Gerät in der Liste:** ein anderes Kabel (eines, das Daten überträgt), ein anderer USB-Anschluss, oder die BOOT-Taste beim Einstecken (Schritt 2).
- **Ein Fehler beim Verbinden:** „Disconnect“ klicken, Kabel abziehen, wieder einstecken, „Connect“.
- **„Writing at …“ bleibt stehen:** wieder bei „Connect“ anfangen. Kaputt gehen kann nichts: Der eingebaute Lader des Chips lässt sich nicht überschreiben, das Board kann also immer wieder geflasht werden.
- **Kuboli startet nach „Program“ nicht:** die Adresse prüfen. Sie muss `0x0` sein.
