# ADR 0014: Audio codec driver: esp_codec_dev

Status: accepted (2026-10-16), updated to 1.6.2 (Renovate)

## Context
Playback goes through the ES8311 (I²C 0x18, I²S MCLK 42, BCLK 9, LRCK 45, DOUT 8) and the NS4150B amplifier (enable GPIO46). Recording would later go through the ES7210 (phase 13), see [hardware.md](../hardware.md). According to [ADR 0013](0013-display-touch-drivers.md) we take maintained single components instead of the complete Waveshare BSP.

`espressif/esp_codec_dev` (Espressif, esp-adf, Apache-2.0, no further dependencies) has drivers for the ES8311 and the ES7210. Versions in the ESP Component Registry as of 2026-10-16: 2.0.0-beta1 to beta5 (from 2026-07-29), 1.6.2 (2026-07-23), 1.5.11 (2026-07-03). The Waveshare BSP v2.0.1 requires `~1.5`.

## Options
- **A: `esp_codec_dev`**, pinned
- **B:** an own ES8311 driver after the datasheet

## Decision
**A, `espressif/esp_codec_dev` 1.5.11, pinned exactly.** That is the stable line the Waveshare BSP is built against. 1.6 adds reference counting for shared codecs and fixes for reusing instances, neither of which we need at present. The 2.0 line is still beta. Decided by the user on 2026-10-16. Later updated to 1.6.2 by Renovate (pre-releases excluded, 2.0.0-beta5 rejected).

## Consequences
- I²S and the ES8311 are wrapped in `board_audio`. The ES8311 parameters follow the Waveshare BSP (slave mode, external MCLK, PA not inverted). Unlike it, we set `pa_voltage` to 3.3 V, because according to the schematic the NS4150B hangs on VCC3V3 (BSP: 5.0 V).
- **Child protection:** `board_audio` caps the volume (fixed on the device: upper limit 100 with sounds at most −12 dBFS, see [hardware.md](../hardware.md)). Since 2026-10-17 the volume is adjustable in the parents' menu (0 = mute to 100), default 60, because 90 was too loud for the user in everyday use.
- Only the I²S transmit channel is set up. For the microphone (ES7210, phase 13) `board_audio` would get the receive channel; until then it is locked ([ADR 0024](0024-microphone-lock.md)).
- Audio is open only while sounds play: an enabled I²S channel holds a power lock and keeps the chip out of light sleep ([power.md](../power.md)).
- Listed in `THIRD_PARTY_NOTICES.md`.
