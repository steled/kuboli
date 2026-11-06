# Funk-Test: „Telefoniert Kuboli nach Hause?“

Phase 11, Punkt 3. Die Offline-Firmware darf **keinen** Funk senden: keine WLAN-Frames (auch keine Probe Requests) und keine Bluetooth-Werbung. Das Netzwerk-Gate belegt am Binary, dass kein Funk-Code einkompiliert ist ([ADR 0007](../../docs/adr/0007-kein-netzwerk.md)). Dieser Test belegt es am laufenden Gerät.

**Stand:** noch nicht durchgeführt (siehe [security-report.md](../../docs/security-report.md), B6). Die WLAN-Karte im Entwicklungslaptop (Intel Wi-Fi 6E AX211) kann unter Windows keinen Monitor-Modus, unter Linux mit `iwlwifi` schon. Weg: den Laptop von einem Linux-Live-USB-Stick starten (z. B. Ubuntu), `iw` und `tcpdump` nachinstallieren, Skript ausführen.

## Was man braucht
- Eine WLAN-Karte mit Monitor-Modus unter Linux: die Intel-Karte des Laptops unter einem Live-Linux, oder ein USB-Adapter z. B. mit Chipsatz MediaTek MT7612U oder Atheros AR9271.
  - Unter WSL2 lässt er sich wie das Board mit `usbipd` durchreichen; der WSL-Kernel braucht dann den passenden Treiber.
  - Einfacher ist ein Linux-Rechner oder ein Raspberry Pi.
- `iw`, `tcpdump`, Root-Rechte.
- Für Bluetooth: ein Rechner mit Bluetooth, der Werbung (Advertising) passiv mithört, z. B. `bluetoothctl` unter Linux.

## Ablauf
1. **MAC-Adressen des Geräts** auslesen: `esptool read-mac`. Die Basis-MAC ist die WLAN-Station-MAC; die Bluetooth-MAC ist laut Espressif die Basis-MAC + 2.
2. **WLAN, 30 Minuten:**
   ```
   sudo tools/network-audit/wifi-capture.sh wlan1 AA:BB:CC:DD:EE:FF 30
   ```
   Während der Aufnahme: Kuboli einschalten (Neustart), bedienen, den Bildschirm ausgehen und Kuboli schlafen lassen, wieder wecken. Das Skript hört auf allen Kanälen 1–13 und zählt die Frames, die von der MAC des Geräts gesendet werden.
   - **Erwartet:** 0 Frames.
3. **Gegenprobe:** Mit einem Gerät, das sicher funkt, zum Beispiel einem Handy (MAC aus den WLAN-Einstellungen; die zufällige MAC beachten), kurz aufnehmen. Es müssen Frames erscheinen. Sonst taugt der Aufbau nicht.
4. **Bluetooth:** `bluetoothctl`, dann `scan on`, 5 Minuten bei denselben Zuständen. Die Bluetooth-MAC des Geräts darf nicht erscheinen.
5. **Ergebnis** in [security-report.md](../../docs/security-report.md) eintragen: Datum, Firmware-Version und SHA-256 der `kuboli.bin`, Dauer, Zahl der Frames, Gegenprobe.

## Werks-Firmware
Die Analyse der Werks-Firmware (Phase 3) steht in [factory-firmware.md](../../docs/factory-firmware.md). Ein Mitschnitt im isolierten Test-WLAN ist nur für die Werks-Firmware sinnvoll und braucht die Zustimmung des Nutzers.
