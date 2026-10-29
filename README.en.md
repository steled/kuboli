<p align="center"><img src="branding/kuboli-symbol.svg" width="120" alt="Kuboli logo"></p>

# Kuboli – your glowing friend

Kuboli is a virtual pet for the Waveshare ESP32-S3-Touch-AMOLED-2.16: a glowing, cube-shaped pocket companion for children aged about 5 and up. Kuboli runs **fully offline**, with no ads, no purchases and no data collection. It is more a pet with small chores than a toy: a few minutes a day are enough.

**Pronunciation:** [ˈkjuːboli], "KYOO-boh-lee" (like *cube*). Name: *cube* + suffix. [Deutsche Version](README.md)

| | | |
|:---:|:---:|:---:|
| <img src="docs/images/kuboli-baby.png" width="240" alt="Kuboli as a happy baby"><br>A happy baby | <img src="docs/images/kuboli-fuettern.png" width="240" alt="An apple dragged to Kuboli"><br>Feeding: drag an apple to Kuboli | <img src="docs/images/kuboli-waschen.png" width="240" alt="Kuboli washed with soap"><br>Washing: rub the spots away |
| <img src="docs/images/kuboli-spielt.png" width="240" alt="Kuboli plays"><br>Playing | <img src="docs/images/kuboli-winkt.png" width="240" alt="Kuboli waves"><br>Greeting when picked up | <img src="docs/images/kuboli-nacht.png" width="240" alt="Kuboli sleeps at night"><br>Night rest |
| <img src="docs/images/kuboli-ausruhen.png" width="240" alt="Kuboli needs a rest"><br>A break after lots of play | <img src="docs/images/kuboli-akku.png" width="240" alt="Kuboli needs power"><br>Battery note | <img src="docs/images/kuboli-eltern-menue.png" width="240" alt="Parents' menu"><br>Parents' menu |

*Images from the PC simulator; the user interface is German for now. On the device the display corners are rounded.*

## What Kuboli does
- **Needs:** hunger, energy, fun and cleanliness. A thought bubble shows what is missing, and Kuboli softly calls for attention at most every two hours, never at night.
- **Care by finger:** drag apples to Kuboli, rub with the soap, play, stroke (swipe) and tickle (quick taps). Moon button to put it to bed.
- **Motion:** Kuboli looks where you tilt the device, greets you in different ways when you pick it up, and gets dizzy for a moment after hard shaking.
- **Growing up:** a new Kuboli waits in a wiggling gift box and hatches when tapped, then baby, child, adult. Kuboli cannot die; being forgotten only makes it sad, and some attention cheers it up quickly.
- **Child-friendly limits:** night rest (default 19:30–7:00), a break after lots of play, large touch targets, basic functions understandable without reading.
- **Parents' menu** (press the top bar for three seconds): clock, automatic summer time, night rest, volume, "new Kuboli".
- **Memory and battery:** the game and settings survive switching off and an empty battery. Kuboli saves power while the screen is dark and says when it wants to be charged.

## Hardware
[Waveshare ESP32-S3-Touch-AMOLED-2.16](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16): ESP32-S3 with 8 MB PSRAM and 16 MB flash, 480 × 480 AMOLED with touch, motion sensor, clock, speaker, LiPo battery with charger. Details and sources: [docs/hardware.md](docs/hardware.md) (German).

## Build it yourself
You need Docker; ESP-IDF runs in a pinned container ([docs/toolchain.md](docs/toolchain.md)).

```sh
tools/build.sh                 # firmware, size report, network check, SBOM
make -C tests                  # host tests (with sanitizers)
```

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

## Status
Built in phases ([docs/PROJEKT-PROMPT.md](docs/PROJEKT-PROMPT.md), German); decisions as ADRs in [docs/adr/](docs/adr/), current state in [docs/STATUS.md](docs/STATUS.md), changes in the [CHANGELOG](CHANGELOG.md).

- ✅ Phases 0–7: decisions, repo, toolchain and CI, hardware, game core, user interface, save game
- 🔄 Phase 8: power (power saving, battery notes, runtime measurement)
- 🔄 Phase 9: own sounds
- 🔄 Phase 11: security and privacy review ([report](docs/security-report.md), [threat model](docs/threat-model.md), in German)
- ⏳ next: release 1.0 (the board comes in Waveshare's case)

## What is in the device
This list comes from checking the finished firmware. If it no longer matches the device, the build fails.

<!-- firmware-facts:start -->
| Feature | In the device | Proven on every build by |
|---|---|---|
| Wi-Fi, Bluetooth, internet | ❌ not present | no radio or network symbols, no radio part (PHY, RF calibration) linked: the chip cannot transmit |
| Connections to the outside | ❌ none | no URLs, host names or IP addresses in the firmware |
| Microphone | ❌ locked | switched off, reading blocked at link time, no microphone driver ([ADR 0024](docs/adr/0024-mikrofon-sperre.md), in German) |
| USB commands for measurements and tests | ❌ not present | switched off, no measurement code linked |
| Protection against stack overflows | ✅ on | setting `strong` |

Checked by `tools/network-gate.sh` on the built binary; its output comes with every release (`network-gate.txt`). More checks: [security report](docs/security-report.md) (in German).
<!-- firmware-facts:end -->

## Safety
- **Battery (LiPo):** do not charge unattended; do not damage or crush it; keep it away from heat.
- **Privacy:** no network functions; the build checks that no Wi-Fi or Bluetooth code is linked ([ADR 0007](docs/adr/0007-kein-netzwerk.md)). Please report vulnerabilities as described in [SECURITY.md](SECURITY.md).

## License
Code MIT ([LICENSE](LICENSE)), assets and images CC BY 4.0 ([ASSETS.md](ASSETS.md)), fonts SIL OFL 1.1. Third-party code: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
