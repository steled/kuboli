# Radio test: "Does Kuboli phone home?"

Phase 11, item 3. The offline firmware must send **no** radio at all: no Wi-Fi frames (not even probe requests) and no Bluetooth advertising. The network gate proves on the binary that no radio code is compiled in ([ADR 0007](../../docs/adr/0007-kein-netzwerk.md)). This test proves it on the running device.

**State:** not done yet (see [security-report.md](../../docs/security-report.md), B6). The Wi-Fi card in the development laptop (Intel Wi-Fi 6E AX211) has no monitor mode under Windows, but does under Linux with `iwlwifi`. The way: boot the laptop from a Linux live USB stick (e.g. Ubuntu), install `iw` and `tcpdump`, run the script.

## What you need
- A Wi-Fi card with monitor mode under Linux: the laptop's Intel card under a live Linux, or a USB adapter, e.g. with a MediaTek MT7612U or Atheros AR9271 chipset.
  - Under WSL2 it can be passed through with `usbipd` like the board; the WSL kernel then needs the matching driver.
  - A Linux machine or a Raspberry Pi is simpler.
- `iw`, `tcpdump`, root rights.
- For Bluetooth: a machine with Bluetooth that passively listens to advertising, e.g. `bluetoothctl` on Linux.

## Steps
1. **Read the device's MAC addresses**: `esptool read-mac`. The base MAC is the Wi-Fi station MAC; the Bluetooth MAC is the base MAC + 2 according to Espressif.
2. **Wi-Fi, 30 minutes:**
   ```
   sudo tools/network-audit/wifi-capture.sh wlan1 AA:BB:CC:DD:EE:FF 30
   ```
   During the capture: switch Kuboli on (restart), use it, let the screen go off and Kuboli sleep, wake it again. The script listens on all channels 1–13 and counts the frames sent from the device's MAC.
   - **Expected:** 0 frames.
3. **Counter-check:** capture briefly with a device that certainly transmits, for example a phone (MAC from its Wi-Fi settings; mind the random MAC). Frames must appear. Otherwise the setup is no good.
4. **Bluetooth:** `bluetoothctl`, then `scan on`, 5 minutes in the same states. The device's Bluetooth MAC must not appear.
5. **Result** into [security-report.md](../../docs/security-report.md): date, firmware version and SHA-256 of `kuboli.bin`, duration, number of frames, counter-check.

## Factory firmware
The analysis of the factory firmware (phase 3) is in [factory-firmware.md](../../docs/factory-firmware.md). A capture in an isolated test Wi-Fi only makes sense for the factory firmware and needs the user's consent.
