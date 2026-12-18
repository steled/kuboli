# Radio test: "Does Kuboli phone home?"

Phase 11, item 3. The offline firmware must send **no** radio at all: no Wi-Fi frames (not even probe requests) and no Bluetooth advertising. The network gate proves on the binary that no radio code is compiled in ([ADR 0007](../../docs/adr/0007-no-network.md)). This test proves it on the running device.

**State:** done 2026-11-14 with v0.17.0, repeated 2026-12-18 with the ESP-IDF 5.5.7 build of `main`, both passed ([security-report.md](../../docs/security-report.md), B6), with a Raspberry Pi 4 as below.

**When to repeat it:** when a release build's `radio-check.txt` (and its release notes) say "CHANGED": a new bootloader, another ESP-IDF, or changed radio rules in the gate (`tools/radio-check.sh`). After a passed test: `tools/radio-check.sh firmware/build tools/radio-baseline.txt --record vX.Y.Z DATE` and commit the baseline.

## The way that worked: Raspberry Pi 4 with Kali and Nexmon
The Pi's built-in Wi-Fi (Broadcom) has no monitor mode with the normal driver; Kali packages the Nexmon patches ([Kali blog, 2025-07-22](https://www.kali.org/blog/raspberry-pi-wi-fi-glow-up/)).
1. Kali "Raspberry Pi 4 (64-bit)" from kali.org onto a card (Raspberry Pi Imager, own image), the Pi on Ethernet (the Wi-Fi is for listening). Log in, change the default password, `sudo systemctl enable --now ssh`.
2. `sudo apt update && sudo apt full-upgrade -y && sudo apt install -y brcmfmac-nexmon-dkms firmware-nexmon tcpdump`, reboot. `modinfo brcmfmac | grep filename` must point to `updates/dkms`.
3. `sudo airmon-ng start wlan0` ("Unknown error 524" is expected); `iw dev` shows `wlan0mon` as monitor. Switching channels with `iw dev wlan0mon set channel N` works (checked on 1, 6, 11; kernel 6.12).
4. Counter-check first: `sudo ./wifi-capture.sh wlan0mon <an access point's BSSID> 1` must find frames. Any access point that certainly transmits will do, also a neighbour's; list them from the beacons: `sudo timeout 15 tcpdump -i wlan0mon -e -l type mgt subtype beacon`. (`iw dev wlan0 scan` stays empty while `wlan0mon` listens.) At the end the script prints "note: wlan0mon stays in monitor mode": Nexmon refuses the switch back, which is fine for the next run. Then the device's MAC for 30 min, then `bluetoothctl --timeout 300 scan on | tee bt.txt` and look for the Bluetooth address (`grep -ci <BT-MAC> bt.txt` must be 0, `grep -c NEW bt.txt` above 0).
5. The Pi runs in UTC: mind the times when noting them.

The laptop's Intel Wi-Fi 6E AX211 has no monitor mode under Windows, but does under Linux with `iwlwifi` (a live USB stick); not needed any more.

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
