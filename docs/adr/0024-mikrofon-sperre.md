# ADR 0024: Mikrofon-Sperre im Release

Status: akzeptiert (2026-10-29)

## Kontext
- Phase 11 verlangt: Das Mikrofon bleibt im Release aus, bis Phase 13 abgeschlossen und geprüft ist, „per Kconfig und Binär-Audit nachweisbar“ ([PROJEKT-PROMPT.md](../PROJEKT-PROMPT.md), Phase 11, Punkt 7).
- Die beiden Mikrofone hängen analog am ES7210 (I²C 0x40). Dessen Daten kämen nur über I²S DIN (GPIO 10) zum ESP32-S3 ([hardware.md](../hardware.md)). Der ES7210 hängt an ALDO1, das auch die Wiedergabe versorgt; abschalten lässt sich die Versorgung also nicht.
- Bisher richtete `board_audio` nur den I²S-Sendekanal ein ([ADR 0014](0014-audio-codec-treiber.md)). Das war eine Aussage über den Quelltext.
- **Befund (2026-10-29):** Das fertige ELF enthielt trotzdem `i2s_channel_read` und `es8311_set_mic_gain`. Die I²S-Datenschnittstelle von `esp_codec_dev` verweist auf den Lesepfad, auch wenn wir nur abspielen. Eine reine Symbolprüfung hätte „Mikrofon nicht nachweisbar aus“ ergeben.

## Entscheidung
Drei Sperren, jede am gebauten Ergebnis geprüft (`tools/network-gate.sh`, bei jedem Firmware-Build):

1. **Kconfig** `CONFIG_KUBOLI_MICROPHONE`, Standard aus (`firmware/main/Kconfig.projbuild`, `sdkconfig.defaults`). Eingeschaltet bricht der Build ab (`#error` in `board_audio.c`), bis es Phase 13 gibt. Das Gate verlangt die Zeile `# CONFIG_KUBOLI_MICROPHONE is not set` in der gebauten `sdkconfig`.
2. **Linker-Sperre:** `-Wl,--wrap=i2s_channel_read` leitet jeden Aufruf, auch aus `esp_codec_dev`, auf `__wrap_i2s_channel_read` um. Diese Funktion liest nichts und gibt `ESP_ERR_NOT_SUPPORTED` zurück. Weil die echte Lesefunktion dann niemand mehr aufruft, entfernt der Linker sie ganz. Das Gate verlangt `__wrap_i2s_channel_read` und verbietet `i2s_channel_read`.
3. **Kein ES7210-Treiber:** Das Gate verbietet `es7210_*`-Symbole.

## Geprüft
- `tools/tests/test-network-gate.sh` (Host-Test-Job): Kleine Host-ELFs mit jeder einzelnen Verletzung fallen durch. Geprüft werden Mikrofon an, Schalter fehlt, Sperre fehlt, echte Lesefunktion gelinkt, ES7210-Treiber gelinkt. Zur Gegenprobe besteht ein sauberes ELF.
- Gegenprobe an der echten Firmware: Ohne die Linker-Sperre meldet das Gate „reading from I2S is not blocked“ und „the real I2S read is linked“, der Build bricht ab.
- Am Board (2026-10-29): Start ohne Fehler, Wiedergabe unberührt (die Sperre betrifft nur das Lesen).

## Konsequenzen
- Phase 13 muss die Sperre bewusst lösen: Kconfig an, Wrap entfernen, ES7210 einrichten. Jede dieser Änderungen ist im Gate sichtbar und braucht die Prüfung aus Phase 11.
- Gefunden nebenbei: Das Gate ließ die URL-Suche still aus, wenn `objcopy` das ELF nicht lesen konnte, und meldete trotzdem OK. Jetzt bricht es ab; zwei Tests sichern das.
