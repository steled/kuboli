# Installing Kuboli

**English** · [Deutsch](install.de.md)

This guide is for parents without programming experience. You put Kuboli on the board once, in the browser, without installing a program. It takes about 15 minutes. Later updates come from the TF card in the parents' menu (see [If something is wrong](handover.md#if-something-is-wrong)).

## What you need
- The board **Waveshare ESP32-S3-Touch-AMOLED-2.16** ([product page](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)).
- A **USB-C cable that carries data** (some charging cables only carry power; if the board does not show up below, try another cable).
- A computer with **Chrome, Edge or Opera** (Windows, macOS or Linux). Firefox and Safari cannot talk to the board.

**Good to know:** installing Kuboli replaces the software the board came with (a voice assistant that sends audio to a cloud service). How to get it back is at the end.

## 1. Download Kuboli
1. Open the [latest release](https://github.com/steled/kuboli/releases/latest).
2. Under "Assets", download **`kuboli-full.bin`** (about 1.7 MB).

*Optional, for the careful:* the file `SHA256SUMS` in the same release lists the file's checksum. On Windows `certutil -hashfile kuboli-full.bin SHA256` shows it, on macOS and Linux `shasum -a 256 kuboli-full.bin`. Both must be the same.

## 2. Connect the board
1. Plug the board into the computer with the USB-C cable.
2. Open **[espressif.github.io/esptool-js](https://espressif.github.io/esptool-js/)**, Espressif's official flashing page (Espressif makes the chip on the board).
3. Leave "Baudrate" at **921600** and click **Connect**.
4. The browser asks which device: choose the one called **"USB JTAG/serial debug unit"** (on Windows with a COM number) and click "Connect".
5. The page now shows "Connected to device: ESP32-S3 …".

If the board does not appear in the list: unplug the cable, **hold the BOOT key** (on the board's top edge), plug the cable back in, release BOOT and try again.

## 3. Install
**The first time** (the board still has its original software):
1. Click **Erase Flash** and confirm. This removes the original software completely and can take up to a minute.
2. Under "Program", click **Add File** if there is no row yet.
3. In the row, set **Flash Address** to **`0x0`**. The page suggests `0x1000`; that is wrong for this board, and Kuboli would not start.
4. Choose `kuboli-full.bin` as the file.
5. Leave "Flash Mode", "Flash Frequency" and "Flash Size" at **keep**; leave the box **"Erase all" empty**.
6. Click **Program**. Below, "Writing at …" counts up to 100 % (about 10 to 30 seconds). Do not unplug the cable meanwhile. At the end it says **"Hash of data verified."**: everything arrived correctly, and the board restarts by itself.
7. Click **Disconnect**.

**Installing again later** (for example to repair a device): do the same **without "Erase Flash"** (and with "Erase all" empty). Kuboli then keeps its save game: the file ends before the place where Kuboli keeps it. "Erase Flash" would start a brand new Kuboli.

## 4. The first start
1. If the screen stays dark: hold the **PWR** key for about 4 seconds until the board is off, then press it briefly.
2. Kuboli starts in a present. Before your child unwraps it, set the clock in the parents' menu: press the bar with the symbols at the top for three seconds.
3. The [hand-over checklist](handover.md) and the [text to read aloud](read-aloud.md) explain the rest.

## Getting the original software back
Waveshare publishes a recovery image of the board's software: [`ESP32-S3-Touch-AMOLED-2.16-FactoryOnly-260318.bin`](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16/tree/main/firmware) (about 15 MB). Install it the same way: connect, **Erase Flash**, the file at address **`0x0`**, **Program**. The board then starts Waveshare's demo app (not the voice assistant it was delivered with). Kuboli and its save game are gone afterwards.

## If it does not work
- **No device in the list:** another cable (one that carries data), another USB port, or the BOOT key while plugging in (step 2).
- **An error when connecting:** click "Disconnect", unplug the cable, plug it in again, "Connect".
- **"Writing at …" stops:** start again from "Connect". Nothing can break: the chip's own loader cannot be overwritten, so the board can always be flashed again.
- **Kuboli does not start after "Program":** check the address. It must be `0x0`.
