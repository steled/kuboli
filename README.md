<p align="center"><img src="branding/kuboli-symbol.svg" width="120" alt="Kuboli-Logo"></p>

# Kuboli – dein leuchtender Freund

Kuboli ist ein virtuelles Haustier für das Waveshare ESP32-S3-Touch-AMOLED-2.16: ein leuchtender, würfelförmiger Taschenbegleiter für Kinder ab etwa 5 Jahren. Kuboli läuft **vollständig offline**, ohne Werbung, Käufe oder Datenerhebung. Es ist eher ein Haustier mit kleinen Aufgaben als ein Spielzeug: ein paar Minuten am Tag genügen.

**Aussprache:** [ˈkjuːboli], „KJU-bo-li“ (wie engl. *cube*), englisch „KYOO-boh-lee“. Die naheliegende deutsche Lesart „Ku-bo-li“ ist ebenfalls in Ordnung. Herleitung: *cube* + Endung. [English version](README.en.md)

| | | |
|:---:|:---:|:---:|
| <img src="docs/images/kuboli-baby.png" width="240" alt="Kuboli als Baby, fröhlich"><br>Ein fröhliches Baby | <img src="docs/images/kuboli-fuettern.png" width="240" alt="Ein Apfel wird zu Kuboli gezogen"><br>Füttern: Apfel zu Kuboli ziehen | <img src="docs/images/kuboli-waschen.png" width="240" alt="Kuboli wird mit Seife gewaschen"><br>Waschen: Flecken wegrubbeln |
| <img src="docs/images/kuboli-spielt.png" width="240" alt="Kuboli spielt"><br>Spielen | <img src="docs/images/kuboli-winkt.png" width="240" alt="Kuboli winkt"><br>Begrüßung beim Hochheben | <img src="docs/images/kuboli-nacht.png" width="240" alt="Kuboli schläft nachts"><br>Nachtruhe |
| <img src="docs/images/kuboli-ausruhen.png" width="240" alt="Kuboli muss sich ausruhen"><br>Pause nach viel Spielen | <img src="docs/images/kuboli-akku.png" width="240" alt="Kuboli braucht Strom"><br>Akku-Hinweis | <img src="docs/images/kuboli-eltern-menue.png" width="240" alt="Eltern-Menü"><br>Eltern-Menü |

*Bilder aus dem PC-Simulator; auf dem Gerät sind die Ecken des Displays abgerundet.*

## Was Kuboli kann
- **Bedürfnisse:** Hunger, Energie, Spaß und Sauberkeit. Kuboli zeigt mit einer Denkblase, was ihm fehlt, und ruft höchstens alle zwei Stunden leise nach Aufmerksamkeit, nie nachts.
- **Pflege per Finger:** Äpfel zu Kuboli ziehen, mit der Seife rubbeln, spielen, streicheln (wischen) und kitzeln (schnell tippen). Mond-Knopf zum Schlafenlegen.
- **Bewegung:** Kuboli schaut in die Richtung, in die man das Gerät neigt, freut sich mit wechselnden Begrüßungen, wenn man es hochhebt, und ist nach zu starkem Schütteln kurz verwirrt.
- **Wachsen:** Ein neues Kuboli wartet in einem wackelnden Geschenkpaket und schlüpft beim Antippen, dann Baby, Kind, groß. Kuboli kann nicht sterben; vergessen macht es höchstens traurig, und Zuwendung tröstet es schnell.
- **Nachtlicht:** In der Nachtruhe schaltet die rechte Taste Mond und Sterne ein (drei Helligkeiten). Der Mond wandert und nimmt ab, bis er nach 30 Minuten ausdimmt.
- **Kinderfreundliche Grenzen:** Nachtruhe (Standard 19:30–7:00), Spielpause nach viel Spielen, große Bedienflächen, Grundfunktionen ohne Lesen verständlich.
- **Eltern-Menü** (drei Sekunden auf die obere Leiste drücken): Uhrzeit, automatische Sommerzeit, Nachtruhe, Lautstärke, „Neues Kuboli“.
- **Gedächtnis und Akku:** Spielstand und Einstellungen bleiben über Ausschalten und leeren Akku erhalten. Kuboli spart Strom bei dunklem Bildschirm und sagt, wann es geladen werden möchte.

Einen Text, mit dem Eltern Kuboli ihren Kindern vorstellen können, gibt es in [docs/vorlesetext.md](docs/vorlesetext.md). Was vor der Übergabe an ein Kind zu tun ist: [docs/uebergabe.md](docs/uebergabe.md).

## Hardware
[Waveshare ESP32-S3-Touch-AMOLED-2.16](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16): ESP32-S3 mit 8 MB PSRAM und 16 MB Flash, 480 × 480 AMOLED mit Touch, Lagesensor, Uhr, Lautsprecher, LiPo-Akku mit Ladechip. Details und Quellen: [docs/hardware.md](docs/hardware.md).

## Selbst bauen
Voraussetzung ist Docker; ESP-IDF läuft in einem gepinnten Container ([docs/toolchain.md](docs/toolchain.md)).

```sh
tools/build.sh                 # Firmware bauen, Größenbericht, Netzwerk-Prüfung, SBOM
make -C tests                  # Tests auf dem PC (mit Sanitizern)
```

**Achtung:** Das Flashen ersetzt die Werks-Firmware des Boards. Vorher den Flash sichern; wie das geht und wie man zurückkommt, steht in [docs/flash-restore.md](docs/flash-restore.md).

```sh
cd firmware/build
esptool --chip esp32s3 --port /dev/ttyACM0 write-flash @flash_args
```

**Uhr stellen** über das USB-Kabel (z. B. nach leerem Akku): `tools/set-clock.py`. Alternativ im Eltern-Menü.

**PIN vergessen** (Eltern-Menü): Kuboli per USB anschließen und `tools/pin-reset.py` ausführen; die PIN ist danach aus.

**PC-Simulator** (SDL2, gleiche Oberfläche wie auf dem Gerät):

```sh
cmake -S simulator -B sim-build -G Ninja && cmake --build sim-build
sim-build/kuboli_sim                 # Fenster
sim-build/kuboli_sim --test          # alle Tests, parallel, je Test ein eigener Prozess
sim-build/kuboli_sim --test pin      # nur Tests, deren Name „pin“ enthält
sim-build/kuboli_sim --test --out o  # dazu die Szenenbilder als PNG nach o/
tools/sim-golden-diff.sh             # geänderte Bilder: alt | neu | Unterschied
sim-build/kuboli_sim --test --update-golden   # neues Aussehen bestätigen
```

Teststrategie: [ADR 0019](docs/adr/0019-teststrategie.md). Vor dem Push alle CI-Jobs lokal: `tools/test-all.sh` (die CI überspringt dann, was lokal bestanden hat), danach `tools/push.sh`.

## Versionen
Versionen folgen [SemVer](https://semver.org/) und ergeben sich aus den [Conventional Commits](https://www.conventionalcommits.org/): `feat` erhöht die Minor-, `fix` die Patch-Version. Ein Release entsteht bewusst, wenn Firmware auf ein Gerät geht: `tools/release.sh` setzt Version, CHANGELOG und Tag; die CI baut beim Tag das GitHub-Release ([ADR 0022](docs/adr/0022-versionen-releases.md)).

## Projektstand
Entwickelt in Phasen ([docs/PROJEKT-PROMPT.md](docs/PROJEKT-PROMPT.md)); Entscheidungen als ADRs in [docs/adr/](docs/adr/), aktueller Stand in [docs/STATUS.md](docs/STATUS.md), Änderungen im [CHANGELOG](CHANGELOG.md).

- ✅ Phase 0–7: Entscheidungen, Repo, Toolchain und CI, Hardware, Spielkern, Oberfläche, Spielstand
- 🔄 Phase 8: Energie (Stromsparen, Akku-Hinweise, Laufzeitmessung)
- 🔄 Phase 9: eigene Klänge
- 🔄 Phase 11: Sicherheits- und Privatsphäre-Prüfung ([Bericht](docs/security-report.md), [Bedrohungsmodell](docs/threat-model.md))
- ⏳ danach: Release 1.0 (das Board steckt im Gehäuse von Waveshare)

Ideen und geplante Erweiterungen: [docs/backlog.md](docs/backlog.md).

## Was im Gerät steckt
Diese Liste entsteht aus der Prüfung der fertigen Firmware. Passt sie nicht mehr zum Gerät, bricht der Build ab.

<!-- firmware-facts:start -->
| Funktion | Im Gerät | Nachweis bei jedem Build | Wo |
|---|---|---|---|
| WLAN, Bluetooth, Internet | ❌ nicht vorhanden | Binary: keine Funk- und Netzwerk-Symbole, kein Funkteil (PHY, RF-Kalibrierung) gelinkt: Der Chip kann nicht senden | [Gate](tools/network-gate.sh), [Gate-Tests](tools/tests/test-network-gate.sh) |
| Verbindungen nach außen | ❌ keine | Binary: keine URLs, Hostnamen oder IP-Adressen in der Firmware | [Gate](tools/network-gate.sh), [Gate-Tests](tools/tests/test-network-gate.sh), [Ausnahmen mit Begründung](tools/network-gate-allowlist.txt) |
| Mikrofon | ❌ gesperrt | Binary: Einstellung aus, Lesen beim Linken gesperrt, kein Mikrofon-Treiber | [Gate](tools/network-gate.sh), [Gate-Tests](tools/tests/test-network-gate.sh), [Sperre](firmware/components/board/board_audio.c), [ADR 0024](docs/adr/0024-mikrofon-sperre.md) |
| USB-Befehle für Messungen und Tests | ❌ nicht vorhanden | Binary: Einstellung aus, kein Messcode gelinkt | [Gate](tools/network-gate.sh), [Gate-Tests](tools/tests/test-network-gate.sh), [Einstellung](firmware/main/Kconfig.projbuild) |
| Schutz vor Speicherüberlauf (Stack-Schutz) | ✅ an | Binary: Einstellung `strong` | [Gate](tools/network-gate.sh), [Gate-Tests](tools/tests/test-network-gate.sh), [sdkconfig.defaults](firmware/sdkconfig.defaults) |
| TF-Karte | ✅ nur das Akku-Log (`KUBOPWR.CSV`, nur wenn es im Admin-Menü eingeschaltet ist) und Firmware-Updates (`*.BIN` im Hauptordner, nur gelesen; eingespielt nur, wenn Eltern es im Eltern-Menü wählen) | Binary: keine anderen Dateinamen oder Endungen auf der Karte in der Firmware | [Gate](tools/network-gate.sh), [Gate-Tests](tools/tests/test-network-gate.sh), [Akku-Log](firmware/main/powerlog.c), [Update](firmware/main/update.c), [ADR 0021](docs/adr/0021-updates.md) |
| Lautsprecher | ✅ an, Lautstärke im Eltern-Menü; Töne höchstens −12 dBFS, Lautstärke höchstens 100 (am Gerät erprobt) | Code: Grenzen beim Kompilieren geprüft | [board_audio.c](firmware/components/board/board_audio.c), [ADR 0014](docs/adr/0014-audio-codec-treiber.md) |
| Spielstand | ✅ im Flash, mit Prüfsumme in zwei Fächern; übersteht Stromausfall | Test: Format, Prüfsumme, Stromausfall an jedem Byte; Fuzzing des Lesers | [test_save.c](tests/test_save.c), [Fuzzer](tests/fuzz/fuzz_save.c), [ADR 0018](docs/adr/0018-spielstand-format.md) |
| USB-Kabel | ✅ Uhr stellen, Zustand und Akku-Log lesen, PIN zurücksetzen, Absturz-Notiz | Code: Befehle zeilenweise, streng geprüft; Entwickler-Befehle siehe oben | [usbcmd.h](firmware/main/usbcmd.h), [usbcmd.c](firmware/main/usbcmd.c) |

**Binary:** geprüft am gebauten Binary; die Ausgabe des Gates liegt jedem Release bei (`network-gate.txt`). **Test:** läuft bei jedem Build in der CI. **Code:** steht im Quelltext, beim Kompilieren geprüft. Weitere Prüfungen: [Sicherheitsbericht](docs/security-report.md).
<!-- firmware-facts:end -->

## Sicherheit
- **Akku (LiPo):** nicht unbeaufsichtigt laden, nicht beschädigen oder quetschen, nicht in der Wärme liegen lassen.
- **Privatsphäre:** keine Netzwerkfunktionen; der Build prüft, dass kein WLAN- oder Bluetooth-Code enthalten ist ([ADR 0007](docs/adr/0007-kein-netzwerk.md)). Schwachstellen bitte nach [SECURITY.md](SECURITY.md) melden.

## Lizenz
Code MIT ([LICENSE](LICENSE)), Assets und Bilder CC BY 4.0 ([ASSETS.md](ASSETS.md)), Schriften SIL OFL 1.1. Fremdcode: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
