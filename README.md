<p align="right"><b>English</b> · <a href="README.de.md">Deutsch</a></p>

<p align="center"><img src="branding/kuboli-symbol.svg" width="120" alt="Kuboli logo"></p>

# Kuboli – your glowing friend

Kuboli is a virtual pet for the Waveshare ESP32-S3-Touch-AMOLED-2.16: a glowing, cube-shaped pocket companion for children aged about 5 and up. Kuboli runs **fully offline**, with no ads, no purchases and no data collection. It is more a pet with small chores than a toy: a few minutes a day are enough.

**Pronunciation:** [ˈkjuːboli], "KYOO-boh-lee" (like *cube*). Name: *cube* + suffix.

<p align="center">
  🔌 fully offline &nbsp;·&nbsp; 🚫 no ads, no purchases, no data &nbsp;·&nbsp; 🔒 microphone locked &nbsp;·&nbsp; 🌙 fixed night rest
</p>

| | | |
|:---:|:---:|:---:|
| <img src="docs/images/kuboli-geschenk.png" width="240" alt="A gift box wiggles"><br>A new Kuboli waits in a gift box | <img src="docs/images/kuboli-baby.png" width="240" alt="Kuboli as a baby with a party hat"><br>Hatched! | <img src="docs/images/kuboli-fuettern.png" width="240" alt="An apple dragged to Kuboli"><br>Feeding: drag an apple to its mouth |
| <img src="docs/images/kuboli-waschen.png" width="240" alt="Kuboli washed with soap"><br>Washing: rub the spots away | <img src="docs/images/kuboli-zaehne.png" width="240" alt="Kuboli gets its teeth brushed"><br>Brushing teeth morning and evening | <img src="docs/images/kuboli-spiele.png" width="240" alt="A choice of five games"><br>Five games to choose from |
| <img src="docs/images/kuboli-umfallen.png" width="240" alt="Kuboli tips over with speed lines"><br>Tilt the device: Kuboli falls over | <img src="docs/images/kuboli-stern.png" width="240" alt="A star flies into the top bar"><br>Well cared for? A star! | <img src="docs/images/kuboli-looks.png" width="240" alt="Children's menu with seven looks"><br>Unlock new looks with stars |
| <img src="docs/images/kuboli-nacht.png" width="240" alt="Kuboli sleeps at night"><br>Night rest | <img src="docs/images/kuboli-timer.png" width="240" alt="Kuboli says: time is up"><br>Timer, e.g. for tablet time | <img src="docs/images/kuboli-eltern-menue.png" width="240" alt="Star diary in the parents' menu"><br>Parents' menu: star diary |

<p align="center"><img src="docs/images/kuboli-kostueme.png" width="840" alt="Kuboli as a baby with a birthday hat, witch hat, bishop's mitre, Santa hat, New Year's hat and bunny ears"><br>
<em>Dressed up on special days: birthday, Halloween, St Nicholas, Christmas, New Year's Eve and Easter</em></p>

*Images from the PC simulator, in German; the user interface can be switched to English in the parents' menu. On the device the display corners are rounded.*

## What Kuboli does

### Care
- **Four needs:** hunger, energy, fun and cleanliness. A thought bubble shows what is missing; Kuboli softly calls at most every two hours, never at night. If it has been sad for a long time, it warns that the day's star is at risk: a clearer call, the screen lights up for a moment and it waves (after 30, 60, 75, 85 and 90 minutes, more insistent towards the end).
- **All by finger:** drag apples to its mouth, rub with the soap, stroke (swipe), tickle (quick taps). In the morning and half an hour before night rest it is time to brush its teeth.
- **Sleep:** the moon button for a nap; during night rest Kuboli sleeps by itself. Put to bed before nursery or school, it waits without getting sad, and its needs fall slowly.

### Play
- **Five games:** hide and seek (behind which bush?), throwing the ball, catching hearts (by tilting or with a finger), a marble maze (tilt Kuboli through three random mazes) and memory (pairs of Kuboli in costumes).
- **Child-friendly limits:** after lots of play Kuboli needs a rest; at the weekend a little more is allowed.

### Motion
- Kuboli looks where you tilt the device and greets you when you pick it up, a little differently each time.
- Put the device on its side or upside down and Kuboli falls over with a swoosh and turns its face along. Shaking too wildly makes it dizzy for a moment.

### Growing up and rewards
- **From gift box to grown-up:** a new Kuboli wiggles in a gift box and hatches when tapped. On its first weekly birthday the baby becomes a child, on its first monthly birthday a grown-up Kuboli, each time with a cake and sparkles.
- **Stars:** if Kuboli was well cared for, a star waits the next morning. A sad spell only costs it after two hours; comforting counts.
- **Seven looks:** classic, hamster, kitten, puppy, blue, green, purple, unlocked with stars in the children's menu.
- Kuboli cannot die. Being forgotten only makes it sad, and some attention cheers it up quickly.

### Special days
- **Birthday:** a party hat and confetti.
- **Costumes, every year by themselves:** a witch hat and bats at Halloween, a bishop's mitre and two filled boots on St Nicholas' Day, a Santa hat and presents from 24 to 26 December, a black and gold party hat with fireworks on New Year's Eve, bunny ears and Easter eggs on Easter Sunday and Monday (the date is computed).

### Night
- **Night rest** (default 19:30–7:00): Kuboli sleeps and the screen goes dark. The chip then goes into its deep sleep and uses almost no power; a key wakes it (the picture takes 3–4 seconds then).
- **Night light:** the right button switches on the moon and stars, in three brightness levels, by day too; then Kuboli sleeps along and wakes when it is switched off by hand. The moon wanders, wanes and fades out after 30 minutes.

## For parents
- **Parents' menu:** press the top bar for three seconds, optionally with a PIN. In it:
  - clock and automatic summer time,
  - night rest and volume,
  - timer (1–120 minutes): Kuboli shows an alarm clock when the time is up,
  - star diary: the last seven days with the reason ("well cared for", "comforted", "tired at bedtime" …),
  - "device": version, update from the TF card, language (German or English) and PIN,
  - "new Kuboli".
- **Update from the TF card:** put the firmware file on the card, choose it in the parents' menu, then pick "now" or "tonight". Kuboli keeps everything it has lived through. If the new firmware does not start, the device goes back to the old one by itself ([ADR 0021](docs/adr/0021-updates.md)).
- **Battery:** the game and settings survive switching off and an empty battery. Kuboli says when it wants to be charged (with the percent left) and when it is full; while charging a battery at the top shows how full it is. At night it uses about 0.3 % of the battery per hour, by day at rest about 2.5 % ([measurements](docs/power.md)).
- **To pass on:** a [read-aloud text](docs/read-aloud.md) ([German](docs/read-aloud.de.md)) for parents to introduce Kuboli to their children, a [page for children](docs/kids.md) ([German](docs/kids.de.md)) to look at or print, and a [hand-over checklist](docs/handover.md) ([German](docs/handover.de.md)).

## Hardware
[Waveshare ESP32-S3-Touch-AMOLED-2.16](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16): ESP32-S3 with 8 MB PSRAM and 16 MB flash, 480 × 480 AMOLED with touch, motion sensor, clock, speaker, LiPo battery with charger. Details and sources: [docs/hardware.md](docs/hardware.md).

## Build it yourself
You need Docker; ESP-IDF runs in a pinned container ([docs/toolchain.md](docs/toolchain.md)).

```sh
tools/build.sh                 # firmware, size report, network check, SBOM
make -C tests                  # host tests (with sanitizers)
```

**Without programming experience:** install Kuboli in the browser, step by step in [docs/install.md](docs/install.md) ([German](docs/install.de.md)). Every release has the single file `kuboli-full.bin` for that.

**Note:** flashing replaces the board's factory firmware. Back up the flash first; how to do that and how to restore it is in [docs/flash-restore.md](docs/flash-restore.md).

```sh
cd firmware/build
esptool --chip esp32s3 --port /dev/ttyACM0 write-flash @flash_args
```

**Set the clock** over the USB cable (e.g. after an empty battery): `tools/set-clock.py`. Or in the parents' menu.

**PC simulator** (SDL2, same user interface as on the device):

```sh
cmake -S simulator -B sim-build -G Ninja && cmake --build sim-build
sim-build/kuboli_sim                 # window
sim-build/kuboli_sim --scenes out    # reference images as PNG
```

## Releases you can check
- **Bit-identical:** building a tag yourself gives exactly the files of its GitHub release; `tools/verify-release.sh` compares them ([ADR 0022](docs/adr/0022-versions-releases.md)).
- **Signed:** tags and each release's `SHA256SUMS` are signed with the maintainer's SSH key; GitHub shows the tags as verified ([ADR 0026](docs/adr/0026-signed-releases.md)). How to check a release: [docs/verify.md](docs/verify.md).
- **Checked for radio on the device:** with v0.17.0 a 30-minute Wi-Fi capture and a Bluetooth scan found nothing from Kuboli. Every later release's notes say whether that test still holds for it (same bootloader, ESP-IDF and gate rules), see [tools/network-audit](tools/network-audit/README.md).

## Status
Built in phases ([docs/roadmap.md](docs/roadmap.md), [how to contribute](CONTRIBUTING.md)); decisions as ADRs in [docs/adr/](docs/adr/), current state in [docs/STATUS.md](docs/STATUS.md), changes in the [CHANGELOG](CHANGELOG.md). Versions are still 0.x: usable every day, still in development; 1.0 comes once power is settled and the device has run some weeks in a family without a serious bug.

- ✅ Phases 0–7: decisions, repo, toolchain and CI, hardware, game core, user interface, save game
- 🔄 Phase 8: power. Deep sleep at night done; runtime in everyday use being measured
- ✅ Phase 11: security and privacy review ([report](docs/security-report.md), [threat model](docs/threat-model.md)), including the radio test on the device
- ✅ Phase 12 so far: browser installation, page for children, signed releases
- ⏳ later: own sounds (phase 9), voice commands (phase 13, after 1.0)

## Fun facts
- **Built with an AI pair:** Kuboli was written together with [Claude Code](https://claude.com/claude-code); almost every commit names it as co-author. The ideas, decisions and every test on the device came from people.
- **About 80 hours** from the first commit (9 October 2026) to the alarm clock (6 November 2026), on 21 days, in about 40 sessions. Estimated with [`tools/worktime.py`](tools/worktime.py) from the commit history and the times of the Claude Code sessions (only the times, no content; [`tools/session-times.py`](tools/session-times.py)): session time without a commit counts as planning and talks. Testing on the device away from the computer and the measuring nights are missing.

| Topic | Hours | Share |
|---|---:|---:|
| User interface, games, features | 22 | 27 % |
| Tests, simulator, CI, releases | 15 | 18 % |
| Power, battery, measurements | 9 | 11 % |
| Hardware, drivers, drawing | 9 | 11 % |
| Documentation, planning | 8 | 10 % |
| Planning and talks without a commit | 8 | 10 % |
| Game core, save game | 6 | 8 % |
| English variant | 5 | 6 % |
| **Total** | **81** | |

- **Tested on every change:** 228 simulator tests, each in German and again in English, check every frame for cut-off, overlapping or corner problems; the save game survives a power cut at every single byte; the reader of the save game is fuzzed.
- **132 texts** in two languages.

## What is in the device
This list comes from checking the finished firmware. If it no longer matches the device, the build fails.

<!-- firmware-facts:start -->
| Feature | In the device | Proof on every build | Where |
|---|---|---|---|
| Wi-Fi, Bluetooth, internet | ❌ not present | binary: no radio or network symbols, no radio part (PHY, RF calibration) linked: the chip cannot transmit | [gate](tools/network-gate.sh), [gate tests](tools/tests/test-network-gate.sh) |
| Connections to the outside | ❌ none | binary: no URLs, host names or IP addresses in the firmware | [gate](tools/network-gate.sh), [gate tests](tools/tests/test-network-gate.sh), [exceptions with reasons](tools/network-gate-allowlist.txt) |
| Microphone | ❌ locked | binary: switched off, reading blocked at link time, no microphone driver | [gate](tools/network-gate.sh), [gate tests](tools/tests/test-network-gate.sh), [lock](firmware/components/board/board_audio.c), [ADR 0024](docs/adr/0024-microphone-lock.md)  |
| USB commands for measurements and tests, admin page | ❌ not present | binary: switched off, neither measurement code nor the admin page linked | [gate](tools/network-gate.sh), [gate tests](tools/tests/test-network-gate.sh), [setting](firmware/main/Kconfig.projbuild) |
| Protection against stack overflows | ✅ on | binary: setting `strong` | [gate](tools/network-gate.sh), [gate tests](tools/tests/test-network-gate.sh), [sdkconfig.defaults](firmware/sdkconfig.defaults) |
| TF card | ✅ only firmware updates (`*.BIN` in the root folder, read only; installed only when parents choose it in the parents' menu) | binary: no other file name or extension on the card in the firmware | [gate](tools/network-gate.sh), [gate tests](tools/tests/test-network-gate.sh), [update](firmware/main/update.c), [ADR 0021](docs/adr/0021-updates.md) |
| Speaker | ✅ on, volume in the parents' menu; sounds at most −12 dBFS, volume at most 100 (tried out on the device) | code: limits checked when compiling | [board_audio.c](firmware/components/board/board_audio.c), [ADR 0014](docs/adr/0014-audio-codec-driver.md)  |
| Save game | ✅ in flash, with a checksum in two slots; survives a power cut | test: format, checksum, power cut at every byte; fuzzing of the reader | [test_save.c](tests/test_save.c), [fuzzer](tests/fuzz/fuzz_save.c), [ADR 0018](docs/adr/0018-save-game-format.md)  |
| USB cable | ✅ set the clock, read the state, reset the PIN, crash note | code: commands line by line, strictly parsed; developer commands see above | [usbcmd.h](firmware/main/usbcmd.h), [usbcmd.c](firmware/main/usbcmd.c) |

**binary:** checked on the built binary; the gate's output comes with every release (`network-gate.txt`). **test:** runs on every build in CI. **code:** in the source, checked when compiling. More checks: [security report](docs/security-report.md).
<!-- firmware-facts:end -->

## Safety
- **Battery (LiPo):** do not charge unattended; do not damage or crush it; keep it away from heat.
- **Privacy:** no network functions; the build checks that no Wi-Fi or Bluetooth code is linked ([ADR 0007](docs/adr/0007-no-network.md)). Please report vulnerabilities as described in [SECURITY.md](SECURITY.md).

## License
Code MIT ([LICENSE](LICENSE)), assets and images CC BY 4.0 ([ASSETS.md](ASSETS.md)), fonts SIL OFL 1.1. Third-party code: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
