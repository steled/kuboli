# ADR 0021: Firmware updates for parents

Status: way B implemented (2026-11-01): installing from the TF card in the parents' menu, tested on the second device

## Context
- The user asked on 2026-10-20: "How will updates be installed in future? Kuboli should keep its state."
- Added on 2026-10-21:
  - The parents install the update while the children and Kuboli are asleep.
  - Kuboli should notice nothing of the update.
- Occasion: the first device goes to a child soon. After that new firmware only reaches the device through the parents.

Frame:
- **No radio:** no Wi-Fi and no Bluetooth ([ADR 0007](0007-kein-netzwerk.md)), so no update over the network.
- **No secure boot** ([ADR 0008](0008-kein-secure-boot.md)). Whoever holds the device can flash over USB anyway. A signature would protect against nothing more here; a check value against broken files is enough.
- **Save game:** it is in its own partition `save` at 0x410000 ([ADR 0009](0009-persistenz-eigene-partition.md), [ADR 0018](0018-spielstand-format.md)).
  - Flashing over USB (`write-flash @flash_args`) only writes the bootloader, the partition table and the app, and leaves `save` alone. Checked on the board (ADR 0009, amendment).
  - New fields are appended; older save games keep loading.
- **Time:** the clock (PCF85063) keeps running on the battery. Kuboli recalculates the decay since the last save from `last_utc` at the start. So a restart costs Kuboli no time.
- **State at the time:**
  - Updates only over USB and `esptool` on the PC, so only for us.
  - The partition table had a single app partition (`factory`, 4 MB) and no fallback app.

## Options

### A: A web flasher in the browser (USB cable)
Parents plug Kuboli into the PC, open a web page and click "Update".

- **Technology:** [esptool-js](https://github.com/espressif/esptool-js) (Espressif, Apache-2.0) through the Web Serial interface. It supports the USB Serial/JTAG reset the ESP32-S3 uses.
- **Browsers:** Web Serial exists only in Chromium browsers (Chrome, Edge) and only over HTTPS ([MDN](https://developer.mozilla.org/en-US/docs/Web/API/Web_Serial_API)). Firefox and Safari cannot do it.
- **Hosting:**
  - A page of our own with a button would need a public HTTPS address.
  - GitHub Pages for private repositories only comes with a paid plan according to community answers; I found no official confirmation.
  - A public repository or page would need the user's explicit consent ([CONTRIBUTING.md](../../CONTRIBUTING.md) rule 2).
- **Without a page of our own:** Espressif's general demo page (espressif.github.io/esptool-js) flashes a local file to a typed-in address. A merged file (`esptool merge-bin`) from 0x0 ends before `save` and would leave the save game alone.
  - Risk: the page has an "Erase Flash" button. It erases the save game too.
  - A mistyped address can make the device unusable until we rescue it over USB.
- **Pros:** nothing changes on the device. The way exists today already (for us through `esptool`).
- **Cons:**
  - Needs a PC with Chrome or Edge.
  - Without a public page of our own the way is error-prone for parents.
  - The device restarts at once, whatever the time of day.

### B: Update from the TF card, installed during the night rest
Parents copy a file `KUBOLI.BIN` onto the TF card and insert it. Kuboli installs it itself in the next night rest.

- **Technology:** ESP-IDF OTA with two app partitions ([documentation](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/system/ota.html)).
  - `esp_ota_write()` takes data from any source, here the card.
  - `esp_ota_end()` checks the image, including the built-in SHA-256; a broken file is rejected.
- **Fallback:** with `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` a new firmware has to confirm itself at its first start.
  - Kuboli only confirms it once the save game is loaded and the UI runs (`esp_ota_mark_app_valid_cancel_rollback()`).
  - If the new firmware crashes before that, the bootloader starts the old one again. So Kuboli stays usable even after a failed update.
- **Sequence:**
  1. When the card is inserted (or at the start), Kuboli checks the file:
     - project name "kuboli" and chip ESP32-S3 (`esp_app_desc`),
     - version newer than the running one,
     - the size fits the partition.
  2. If the file is valid, Kuboli notes the update and waits. Nothing shows on the device; the parents see it in the parents' menu ("Update ready: v1.2.0").
  3. In the night rest, with a dark screen and with USB or at least 50 % battery:
     - save the game,
     - write the new firmware into the free app partition (about 1.2 MB, estimated under a minute),
     - set a "quiet start" flag in RTC memory and restart.
  4. The new firmware starts with a dark screen, without a greeting and without a sound. Kuboli sleeps on; it noticed nothing.
  5. Afterwards Kuboli renames the file (`KUBOLI.OK`), so that it is not installed again. The parents' menu says "Updated to v1.2.0".
  6. If something fails, the old firmware keeps running, and the parents' menu gives the reason.
- **One-off change over USB:** the new partition table has to be flashed once over USB:
  - `otadata` at 0xD000 (8 KB); for it NVS shrinks from 24 to 16 KB, as in Espressif's default table with two OTA slots. Kuboli does not use NVS (no radio).
  - `ota_0` at 0x10000 (4 MB, exactly where `factory` was),
  - `save` and `coredump` stay where they are,
  - `ota_1` at 0x440000 (4 MB).

  The save game stays in place. About 7.7 MB remain free afterwards, e.g. for a speech model in phase 13.
- **Pros:**
  - No PC browser needed, just a card reader.
  - The update happens exactly when everybody is asleep.
  - A failed update falls back to the old firmware.
- **Cons:**
  - More code in the firmware, above all checking the file and the night sequence.
  - A card reader on the PC is needed.
  - The card is within children's reach. Pulling it out does no harm: without a card there is no update, and in the middle of writing the fallback takes over.

### C: We install updates ourselves
The device comes to us, or we come along with the laptop. That is today's way, without new code. It stays as the rescue way in any case.

## Recommendation
**B as the parents' way, C as the rescue way.** A only if there is to be a public page; the user decides that.

B meets the user's wishes most directly:
- The update comes during the night rest.
- Kuboli notices nothing.
- The save game stays.
- A failure does no harm.

## For every way: Kuboli notices nothing
- **Quiet start:** if Kuboli restarts during the night rest or with the "quiet start" flag, the screen stays dark. There is no greeting and no sound, and Kuboli sleeps on. That also applies to flashing over USB at night.
- **Save game:** every new firmware has to load every save game ever shipped.

## The user's addition (IDEAS.md, 2026-10-29)
- "Via SD card and restart, showing the current firmware and choosing the new firmware."
- That means: the parents see the running version in the parents' menu and choose a file from the card; Kuboli then installs it.
- Open for the implementation: how it fits with installing during the night rest. A possible solution: the parents choose by day, it is installed at night. To be settled with the user before B is implemented.

## Test plan (before the code)
- **Old save games (host):**
  - For every version shipped there is a sample save game as a file in the repository (`tests/fixtures/saves/`).
  - It is not a dump of a device. A host program creates it with exactly that version's saving code, with fixed sample values and without a PIN (user, 2026-10-23: "Why do save games go into the repository?").
  - Every new firmware loads all these files with unchanged values.
  - The test runs in the CI, so that no update throws away an old save game. Today's tests rebuild older formats in test code. A frozen file also catches bugs where writing and reading code change together and the test code moves along with them.
- **The firmware's checksum** (user's question, 2026-10-23: "Should we add a CRC check?"):
  - Every ESP-IDF image already carries a checksum and a SHA-256 over the whole image ([documentation](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/system/app_image_format.html)). `esptool image-info` reports "Checksum valid, Validation hash valid" for `kuboli.bin`.
  - None of the options that skip the check at start (`BOOTLOADER_SKIP_VALIDATE_*`) is set.
  - On an update `esp_ota_end()` checks the written image before switching. An own CRC would add nothing; instead the existing check is tested:
    - Host: an update file with a flipped byte, cut short or with a wrong hash is rejected, the old firmware stays active.
    - Board (second device): the same with real files on the card.
- **Update file (host):** the check rejects:
  - a wrong project name,
  - a foreign chip,
  - the same or an older version,
  - a file too large,
  - a file cut short.

  It accepts a valid file.
- **Sequence (simulator):**
  - Update ready: installed at night with a dark screen.
  - Not installed by day, with a lit screen, with a low battery without USB, or while a game or menu is open.
- **Quiet start (simulator):**
  - Restart during the night rest with a saved state: the screen stays dark, no greeting, no sounds.
  - Kuboli sleeps; the values equal those without a restart.
- **Board, on the second device:**
  - Update from the card at night (clock set forward).
  - A deliberately broken firmware: Kuboli falls back to the old one.
  - Card pulled in the middle of writing.
  - Power lost in the middle of writing.
  - The save game unchanged afterwards.

## Decision (user, 2026-10-23)
- **Way B:** update from the TF card. C stays as the rescue way, A is dropped.
- **No use during the update** ("make sure no interaction takes place during the update"):
  - While writing (about a minute) Kuboli takes no input. Touch, keys, picking up and tilting are ignored; the screen stays dark.
  - A key during that time does not wake Kuboli. Only after the quiet restart does Kuboli react again as in the night rest.
  - The update only starts during the night rest, when the screen is dark and nothing is open (no menu, no game, no alarm).
  - Test cases: tapping, keys and picking up while writing have no effect; afterwards everything is as before.

## The change over USB (2026-10-23, user: "we can do the change now")
- **Table** (`firmware/partitions.csv`):
  - `nvs` 0x9000 (16 KB),
  - `otadata` 0xD000 (8 KB),
  - `ota_0` 0x10000 (4 MB),
  - `save` 0x410000 (8 KB, unchanged),
  - `coredump` 0x420000 (128 KB, unchanged),
  - `ota_1` 0x440000 (4 MB).

  Free: 0xF000–0x10000, and from 0x840000 about 7.7 MB.
- **Bootloader:** `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`. The bootloader can only be replaced over USB, so it is on already now.
  - The firmware confirms itself after loading the save game and starting the UI (`esp_ota_mark_app_valid_cancel_rollback()`, log "game started (app ota_0, confirm: ESP_OK)").
  - Anti-rollback stays off, because it burns eFuses.
- **Check** `tools/check-partitions.py` runs on every firmware build, locally and in the CI. It checks:
  - `save` stays at 0x410000 with 8 KB.
  - Two app slots of equal size and no `factory`.
  - 8 KB of `otadata`.
  - No overlap, everything within 16 MB.
  - The app leaves at least 512 KB of room in its slot.
  - Fallback on, anti-rollback off.
  - `flash_args` resets `otadata`.

  It caught the first, overlapping version of the table itself (`otadata` at 0xF000).
- **Board (first device):**
  - The whole flash backed up first (outside the repository, SHA-256 5a6215e9…b7a8).
  - Afterwards Kuboli starts from `ota_0`, and the save game is loaded (`persist: load: ok`, sequence number 132).
- **Old save games:** the test is done (2026-10-23).
  - `tests/save_sample.c` holds the sample.
  - `make -C tests fixture VERSION=v0.9.0` freezes the file.
  - `test_save_fixtures` checks the values and that the old bytes stay the same when saved again.
  - Counter-check: two fields swapped in both writing and reading code. Only this test fails, the round-trip tests do not.
- ~~Open for implementing B: the fallback test with broken firmware on the second device.~~ Done 2026-11-01, see below.

## Decisions for the implementation (user, 2026-11-01)
- **Choice in the parents' menu:** the parents see the running version and the firmware files on the card (`*.BIN` in the root folder, each with its version or the reason it does not fit) and choose one.
- **The parents choose the time:** after the choice, "Tonight" (installed in the next night rest with a dark screen, as above) or "Now" (screen dark for about a minute, then a quiet restart; Kuboli shows the dark screen afterwards, a key wakes it as usual).
- **Only newer versions:** the same and older ones are rejected. Going back is over USB (way C).
- **Board test** with a TF card in the second device.
- File names: the firmware uses FAT without long file names, so 8.3 names (e.g. `KUBOLI.BIN`, `V0_11_0.BIN`).
- **Copy at once** (user's question: "Does the card have to stay in the whole time?"): after the choice Kuboli copies the file into the free app slot right away ("Preparing … NN %", about a minute); then the card may come out. With "Now" it then switches and restarts quietly; with "Tonight" the device remembers the version, also across a restart, and at night only switches (seconds). "Don't install" forgets the note.
- **Place in the menu** (user): the "PIN" button on page 1 becomes the gear "Device": running version, the update's state, "Update …" and the PIN.

## Board test on the second device (2026-11-01)
- **A file of the same version** (`GLEICH.BIN`): rejected as "not newer".
- **A damaged file** (`KAPUTT.BIN`, one byte in the middle flipped): the header fits, copying fails the checksum ("Checksum failed"). Kuboli reports "Copying failed: File damaged" and does not switch.
- **"Now" with v0.10.1:** copied to `ota_1` in about 7 s, switched, restart. The screen stays dark, the save game is unchanged, the new firmware confirms itself, the hardware self-test passes. The menu says "Updated to v0.10.1".
- **"Tonight":** copied, then a restart over USB. The note survives ("Tonight: v0.10.1. You can remove the card."). Card pulled. In the night rest the menu closed after 2 min, the screen went dark, and a little over a second later Kuboli switched.
- **Fallback:** a test firmware v0.10.2 that crashes before confirming (`abort()`) was copied and switched on. After the crash the bootloader started v0.10.1 again by itself; the menu says "Update to v0.10.2 failed, v0.10.1 keeps running". The save game unchanged.
- Fixed on the way: the success message showed in red like an error on the update page (the progress started at "failed").
- Not tested: power lost in the middle of copying. The boot slot stays unchanged then, because switching only happens after complete copying and checking.
