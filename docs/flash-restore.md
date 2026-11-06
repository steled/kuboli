# Backing up and restoring the factory firmware

Applies to the Waveshare ESP32-S3-Touch-AMOLED-2.16 (16 MB flash). The image is copyrighted (Waveshare) and is **never** in the repository.

## Reference
- Image: `factory-flash-1.bin`, 16,777,216 bytes, backed up on 2026-10-16
- SHA-256: `0f1dafad34e60825d421c546d8d0b111fa5807206073ff1ddb959aff4cee6b8b`
- Storage: outside the repository on the development machine, plus a copy in a second place
- Tool: `esptool` v5.4.0 in a venv outside the repository
- Chip state when backed up: secure boot and flash encryption off, key blocks empty (`esptool get-security-info`). The steps below only apply under this condition.

A fallback if our own backup is lost: Waveshare's recovery image (see [factory-firmware.md](factory-firmware.md)). It is identical except for NVS and otadata, but boots into the `factory` app instead of xiaozhi.

## Preparation
```
python3 -m venv ~/.venvs/esptool
~/.venvs/esptool/bin/pip install esptool==5.4.0
```
Attach the board to WSL with usbipd (see [toolchain.md](toolchain.md)); the port is usually `/dev/ttyACM0`.

## Backup (read only)
```
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 read-flash 0 ALL factory-flash-1.bin
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 read-flash 0 ALL factory-flash-2.bin
sha256sum factory-flash-*.bin    # both values must be equal
```
Each read takes about 2 minutes.

## Restore (overwrites the whole flash)
```
sha256sum factory-flash-1.bin    # must match the reference value
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 write-flash \
    --flash-mode keep --flash-freq keep --flash-size keep 0 factory-flash-1.bin
```
`keep` stops esptool from changing the image's bootloader header. esptool checks the hash itself after writing ("Hash of data verified."), about 80 seconds. Check again:
```
~/.venvs/esptool/bin/esptool --port /dev/ttyACM0 read-flash 0 ALL verify.bin
cmp verify.bin factory-flash-1.bin
```
If the board does not respond: hold BOOT, press RESET, release BOOT (bootloader mode), and repeat `usbipd attach` if needed.

## Tested
2026-10-16: image written back, hash confirmed by esptool, read again, byte for byte identical to the backup. The board starts as usual afterwards.
