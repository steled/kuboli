# ADR 0014: Audio-Codec-Treiber: esp_codec_dev 1.5.11

Status: akzeptiert (2026-10-16)

## Kontext
Wiedergabe läuft über den ES8311 (I²C 0x18, I²S MCLK 42, BCLK 9, LRCK 45, DOUT 8) und den Verstärker NS4150B (Enable GPIO46). Aufnahme läuft später über den ES7210 (Phase 13), siehe [hardware.md](../hardware.md). Laut [ADR 0013](0013-display-touch-treiber.md) übernehmen wir gepflegte Einzelkomponenten statt der kompletten Waveshare-BSP.

`espressif/esp_codec_dev` (Espressif, esp-adf, Apache-2.0, keine weiteren Abhängigkeiten) bringt Treiber für ES8311 und ES7210. Versionen in der ESP Component Registry, Stand 2026-10-16: 2.0.0-beta1 bis beta5 (ab 29.07.2026), 1.6.2 (23.07.2026), 1.5.11 (03.07.2026). Die Waveshare-BSP v2.0.1 verlangt `~1.5`.

## Optionen
- **A: `esp_codec_dev`**, gepinnt
- **B:** eigener ES8311-Treiber nach Datenblatt

## Entscheidung
**A, `espressif/esp_codec_dev` 1.5.11, exakt gepinnt.** Das ist die stabile Reihe, gegen die die Waveshare-BSP gebaut ist. 1.6 bringt Referenzzählung für gemeinsam genutzte Codecs und Fehlerkorrekturen bei der Wiederverwendung von Instanzen, beides brauchen wir derzeit nicht. Die 2.0-Reihe ist noch Beta. Entschieden vom Nutzer am 2026-10-16.

## Konsequenzen
- I²S und ES8311 werden in `board_audio` gekapselt. Die ES8311-Parameter folgen der Waveshare-BSP (Slave-Modus, externer MCLK, PA nicht invertiert). Abweichend davon setzen wir `pa_voltage` auf 3,3 V, weil der NS4150B laut Schaltplan an VCC3V3 hängt (BSP: 5,0 V).
- **Kinderschutz:** Die Lautstärke wird in `board_audio` nach oben begrenzt (am Gerät festgelegt: Obergrenze 100 bei Klängen mit höchstens −12 dBFS, siehe [hardware.md](../hardware.md)). Die Lautstärke ist seit 2026-10-17 im Eltern-Menü einstellbar (0 = stumm bis 100), Standard 60, weil 90 dem Nutzer im Alltag zu laut war.
- Zunächst wird nur der I²S-Sendekanal eingerichtet. Für das Mikrofon (ES7210, Phase 13) wird `board_audio` um den Empfangskanal erweitert.
- Eintrag in `THIRD_PARTY_NOTICES.md`.
