# Bedrohungsmodell

Stand: 2026-10-29 (Phase 11). Ergebnisse und Befunde: [security-report.md](security-report.md).

Kuboli ist ein Spielgerät für ein Kind. Es hat kein Netz, kein Konto und keine Cloud ([ADR 0007](adr/0007-kein-netzwerk.md)). Die wichtigsten Risiken sind darum nicht Angriffe aus der Ferne, sondern:
- Privatsphäre (Mikrofon, Funk);
- körperliche Sicherheit (Akku, Lautstärke);
- eine manipulierte Lieferkette.

## Was geschützt wird
| Schutzgut | Warum |
|---|---|
| Privatsphäre des Kindes und der Familie | Ein Gerät im Kinderzimmer darf weder zuhören noch funken. |
| Körperliche Sicherheit | LiPo-Akku, Lautstärke am Ohr. |
| Spielstand | Das Kuboli des Kindes, seine Sterne und Looks; Verlust wäre für das Kind schlimm. |
| Eltern-Einstellungen und PIN | Nachtruhe, Lautstärke, Uhr; das Kind soll sie nicht verstellen. |
| Unversehrtheit der Firmware | Nur Firmware aus diesem Repo soll laufen. |

## Wer angreifen könnte
| Wer | Möglichkeiten | Wahrscheinlichkeit |
|---|---|---|
| **Das Kind selbst** | tippt, schüttelt, drückt Tasten; will an die Eltern-Einstellungen | hoch, harmlos gemeint |
| **Jemand mit dem Gerät und einem PC** (Geschwister, Gäste, wer es ausleiht oder findet) | USB-Kabel: Befehle, Flash lesen und schreiben, eigene Firmware aufspielen | gering |
| **Eine manipulierte TF-Karte** | eine Firmware-Datei (`*.BIN`) anbieten; eingespielt wird sie nur, wenn die Eltern sie im Eltern-Menü wählen ([ADR 0021](adr/0021-updates.md)) | gering |
| **Lieferkette** | manipulierte Abhängigkeit, Toolchain-Image, CI-Action | gering, aber folgenreich |
| **Jemand in Funkreichweite** | nichts, solange kein Funk einkompiliert ist | – |

## Schnittstellen und Gegenmaßnahmen
| Schnittstelle | Risiko | Gegenmaßnahme |
|---|---|---|
| **WLAN und Bluetooth** (im Chip vorhanden) | Daten nach außen, Angriffe aus der Nähe | Nicht einkompiliert. Das Netzwerk-Gate prüft jedes Build auf Funk- und IP-Symbole, URLs und IP-Adressen ([ADR 0007](adr/0007-kein-netzwerk.md)). Funk-Test mit Mitschnitt: offen. |
| **Mikrofone** (ES7210) | Zuhören | Drei Sperren, bei jedem Build geprüft ([ADR 0024](adr/0024-mikrofon-sperre.md)). |
| **USB-C** (USB-Serial-JTAG: Konsole, Flashen, JTAG) | Befehle; Flash lesen (Spielstand, PIN) und schreiben (eigene Firmware) | Befehle zeilenweise und streng geprüft (`usbcmd.c`). Flash und JTAG sind mit Kabel offen, bewusst: Updates und Hilfe bei vergessener PIN laufen darüber. Kein Secure Boot (siehe Bericht). |
| **USB-Befehle zur Entwicklung** (`CHARGE 0`, `ALDO1 0`, `RAILS 0`, `SLEEPUSB`, `MEASURE`, `DEEP`) | Laden bis zum Neustart aus, Ton aus, Strommessung | Nur mit Kabel und PC; beim Neustart wieder normal. Offener Befund: im Release abschalten? |
| **Spielstand im Flash** | kaputte oder manipulierte Daten | Zwei Fächer mit CRC und Wertebereichs-Prüfung, Fuzzing des Parsers ([ADR 0018](adr/0018-spielstand-format.md)). |
| **TF-Karte** | Akku-Log (nur eigene Datei, schreiben und lesen); Firmware-Updates (`*.BIN` im Hauptordner, nur lesen, seit 2026-11-01) | Updates nur nach Prüfung: Projektname und Chip im Abbild, Größe, SHA-256 des Abbilds (`esp_ota_end()`); die neue Firmware muss sich beim ersten Start bestätigen, sonst springt der Bootloader zurück ([ADR 0021](adr/0021-updates.md)). |
| **Touch, Tasten, Lage** | Bedienung durch das Kind | PIN fürs Eltern-Menü; Zufallstest im Simulator mit Störungen ([ADR 0019](adr/0019-teststrategie.md)). |
| **Lautsprecher** | zu laut am Ohr | Pegel aller Klänge höchstens −12 dBFS, Lautstärke nach oben begrenzt ([ADR 0014](adr/0014-audio-codec-treiber.md)). |
| **Akku** | Überladung, Hitze | Laden nur bis 4,1 V; Hinweise zur Akkusicherheit in README und Übergabe-Checkliste. |
| **Lieferkette** | fremder Code im Build | Alle Versionen gepinnt (Docker-Digest, Action-SHAs, Lockfile mit Hashes), SBOM mit CVE-Abgleich bei jedem Build, Renovate. |

## Restrisiken (bewusst getragen)
- **Wer das Gerät und einen PC hat, kann alles:** Flash auslesen (Spielstand, PIN im Klartext) oder eine eigene Firmware aufspielen. Die PIN schützt vor dem Kind, nicht vor einem Erwachsenen mit Kabel ([ADR 0018](adr/0018-spielstand-format.md)). Abhilfe wäre Secure Boot mit Flash-Verschlüsselung; Nutzen und Nachteile stehen im Bericht.
- **Das Stern-Tagebuch** speichert, wann Kuboli traurig war, also indirekt, wann das Kind sich nicht gekümmert hat. Es bleibt auf dem Gerät und ist nur im Eltern-Menü und über USB zu sehen.
