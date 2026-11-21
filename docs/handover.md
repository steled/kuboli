# Handing Kuboli over

**English** · [Deutsch](handover.de.md)

A checklist for handing a device to a child. Putting Kuboli on a new board: [install.md](install.md). Everyday life with Kuboli is described in the parents' part of the [read-aloud text](read-aloud.md).

## Before the hand-over (developers)
1. **Firmware:** install a tagged version, not some state in between.
   - Build afresh after tagging (`tools/release.sh` does it). ESP-IDF reads the version only when configuring; a cached build would otherwise still carry the commit hash.
   - Check before flashing: `esptool image-info firmware/build/kuboli.bin` shows "App version: v…".
   - The version is in the start log and on the device page of the parents' menu.
   - Every version handed out has a frozen sample save game (`tests/fixtures/saves/`, [ADR 0021](adr/0021-updates.md)). So every later firmware loads the child's save game.
2. **Memory layout with two app slots:** a prerequisite for updates from the TF card ([ADR 0021](adr/0021-updates.md)). Check: the start log says "app ota_0" or "app ota_1".
3. **Backup:** back up the whole flash on the PC (`esptool read-flash 0 0x1000000 …`, not into the repository).
4. **Take the microSD card out.** Kuboli does not need it day to day, and a card pulled out is a small part. For an update the parents put it in briefly later.
5. **Charge fully**, until Kuboli says "You can unplug me." ("Das Kabel darf ab." in German).

## Settings in the parents' menu
The parents' menu opens when you press the bar with the symbols at the top for three seconds.

1. Set the **clock and date**; leave **automatic summer time** on (Central European time).
2. Adjust the **night rest** to the child's day (default 7:30 pm to 7:00 am). During the night rest Kuboli sleeps, there are no sounds, and games are off.
3. Set the **volume**.
4. **Language** (page 1, the gear, "Device"): "DE" or "EN". Applies at once and is saved.
5. **PIN** (page 1, the gear, "Device") if the child should not open the parents' menu.
   - Choose a PIN the child will not guess.
   - Forgotten: connect Kuboli by USB to a PC with the project and run `tools/pin-reset.py`.
6. **New Kuboli** (page 2): the child starts with a fresh Kuboli in a present and unwraps it. The settings are kept. Without this step the child takes over the Kuboli from the test phase.

## Night light
- The right-hand key on top of the device switches on the moon and stars, at bedtime and during the day too (Kuboli sleeps then): dim, medium, bright, off. After 30 minutes it fades out by itself.
- Try on the board which level suits the child's room.

## Showing the child
- Read the [read-aloud text](read-aloud.md) together; the [children's page](kids.md) can lie next to Kuboli.
- Feed, wash and play a game together once.
- Say that Kuboli cannot die and is happy about breaks too.
- Agree on a ritual for nursery or school: feed Kuboli in the morning, then put it to bed (the moon). Asleep it is not sad and the star stays safe; it sleeps until woken (a key and the moon, or a little shake).

## Safety
- **Battery (LiPo):** do not charge unattended, do not damage or squeeze it, do not leave it in the heat.
- No radio: Kuboli has neither Wi-Fi nor Bluetooth, and the microphone is off.

## If something is wrong
- **Wrong time** (after an empty battery): set it again in the parents' menu.
- **Kuboli does not respond:** hold the PWR key. After 4 seconds Kuboli switches off; a short press starts it again. The save game stays.
- **Updates:** put the firmware file (`*.BIN`) in the root folder of the TF card, insert the card, choose "Device" → "Update …" in the parents' menu, then "Now" or "Tonight". Kuboli keeps its save game ([ADR 0021](adr/0021-updates.md)).
