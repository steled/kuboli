# ADR 0024: Microphone lock in the release

Status: accepted (2026-10-29)

## Context
- Phase 11 requires: the microphone stays off in the release until phase 13 is done and reviewed, "provable by Kconfig and binary audit" (the original project brief, phase 11, item 7; [roadmap.md](../roadmap.md)).
- The two microphones are analogue, on the ES7210 (I²C 0x40). Their data would only reach the ESP32-S3 through I²S DIN (GPIO 10) ([hardware.md](../hardware.md)). The ES7210 hangs on ALDO1, which also supplies playback; so its supply cannot be switched off.
- Until then `board_audio` only set up the I²S transmit channel ([ADR 0014](0014-audio-codec-treiber.md)). That was a statement about the source code.
- **Finding (2026-10-29):** the finished ELF still contained `i2s_channel_read` and `es8311_set_mic_gain`. `esp_codec_dev`'s I²S data interface refers to the read path, even if we only play. A plain symbol check would have said "microphone not provably off".

## Decision
Three locks, each checked on the built result (`tools/network-gate.sh`, on every firmware build):

1. **Kconfig** `CONFIG_KUBOLI_MICROPHONE`, off by default (`firmware/main/Kconfig.projbuild`, `sdkconfig.defaults`). Switched on, the build stops (`#error` in `board_audio.c`) until there is a phase 13. The gate requires the line `# CONFIG_KUBOLI_MICROPHONE is not set` in the built `sdkconfig`.
2. **Link-time lock:** `-Wl,--wrap=i2s_channel_read` redirects every call, also from `esp_codec_dev`, to `__wrap_i2s_channel_read`. That function reads nothing and returns `ESP_ERR_NOT_SUPPORTED`. Since nobody calls the real read function any more, the linker removes it entirely. The gate requires `__wrap_i2s_channel_read` and forbids `i2s_channel_read`.
3. **No ES7210 driver:** the gate forbids `es7210_*` symbols.

## Checked
- `tools/tests/test-network-gate.sh` (host test job): small host ELFs with each single violation fail. Checked are: microphone on, switch missing, lock missing, the real read function linked, the ES7210 driver linked. As a counter-check, a clean ELF passes.
- Counter-check on the real firmware: without the link-time lock the gate reports "reading from I2S is not blocked" and "the real I2S read is linked", and the build stops.
- On the board (2026-10-29): starts without errors, playback unaffected (the lock only concerns reading).

## Consequences
- Phase 13 has to release the lock deliberately: Kconfig on, remove the wrap, set up the ES7210. Each of these changes shows in the gate and needs the phase 11 review ([issue #25](https://github.com/steled/kuboli/issues/25)).
- Found on the way: the gate silently skipped the URL search when `objcopy` could not read the ELF, and still reported OK. Now it stops; two tests secure that.
