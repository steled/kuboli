# Analyse der Werks-Firmware (Phase 3, Schritt 2)

Stand: 2026-10-16. Grundlage: Flash-Image vom 2026-10-16 (SHA-256 siehe [flash-restore.md](flash-restore.md)). Nur statische Analyse auf dem Image, offline. Dynamische Analyse (Traffic-Mitschnitt) noch nicht durchgeführt.

## Chip-Sicherheit
`esptool get-security-info`: Secure Boot aus, Flash-Verschlüsselung aus, alle Key-Blöcke leer. Das Image liegt im Klartext vor.

## Partitionstabelle (Offset 0x8000)
| Name | Typ/Subtyp | Offset | Größe |
|---|---|---|---|
| nvs | data/nvs | 0x9000 | 24 KiB |
| otadata | data/ota | 0xF000 | 8 KiB |
| phy_init | data/phy | 0x11000 | 4 KiB |
| factory | app/factory | 0x20000 | 6 MiB |
| ota_0 | app/ota_0 | 0x620000 | 3 MiB |
| assets | data/0x82 (SPIFFS) | 0x920000 | 3 MiB |
| storage | data/0x82 (SPIFFS) | 0xC20000 | 3 MiB |

## Apps
| Partition | Projekt | Version | ESP-IDF | Build |
|---|---|---|---|---|
| factory | `phone_s3_lcd_ev_board` | 1 | v5.5.2 | 2026-03-18 15:02 |
| ota_0 | `xiaozhi` | 2.2.4 | v5.5.2 | 2026-03-18 14:34 |

**Aktiv bootet `ota_0` (xiaozhi):** otadata[0] hat Sequenz 1 mit gültiger CRC, otadata[1] ist leer.

xiaozhi ist das Open-Source-Projekt [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) (MIT), ein Sprach-Chatbot auf Basis großer Sprachmodelle, der standardmäßig mit dem Server xiaozhi.me arbeitet. Die im Image gefundene OTA-URL ist dort der Standardwert (`CONFIG_OTA_URL`, [Kconfig.projbuild](https://github.com/78/xiaozhi-esp32/blob/main/main/Kconfig.projbuild)).

## Netzwerkziele (strings)
| Fundstelle | Ziel | Bedeutung |
|---|---|---|
| ota_0 | `https://api.tenclass.net/xiaozhi/ota/` | OTA- und Server-Abfrage (Cloud, China) |
| ota_0 | `https://pcn7cs20v8cr.feishu.cn/wiki/...` | Doku-Link (Feishu-Wiki), vermutlich nur angezeigt |
| ota_0 | `http://192.168.4.1` | eigener Access Point zur WLAN-Einrichtung |
| ota_0 | Hinweise auf MQTT(S), WebSocket, UDP, Opus, „activation“, `uuid`, `serial_number` | Audio-Streaming und Geräteaktivierung beim Cloud-Dienst |
| ota_0 | CA-Zertifikatsbündel (u. a. Entrust) | TLS-Verbindungen |
| factory | `ntp.aliyun.com`, SNTP | Zeitsynchronisation (Alibaba Cloud) |

Keine eingebetteten privaten Schlüssel oder Zertifikate: Alle PEM-Header sind Konstanten der mbedTLS-Parser, ohne Daten dahinter.

## Datenpartitionen
- **assets:** Emoji-Bilder (`happy.png`, `sad.png` …), Schrift `font_puhui_common_30_4.bin`, `srmodels.bin` (Spracherkennungs- bzw. Wake-Word-Modelle), `index.json`. Keine URLs.
- **storage:** belegt (etwa 0,8 MB), kein erkennbarer Inhalt mit URLs.
- **nvs** (nur Schlüsselnamen geprüft): `board/uuid` (Geräte-UUID für die Aktivierung), `phy/cal_*` (WLAN-Kalibrierung), `nvs.net80211/ap.sndchan`. **Keine WLAN-Zugangsdaten** gespeichert. Die WLAN-Hardware und der Access Point waren also schon in Betrieb, ein Heim-WLAN war aber nie eingetragen.

## Abgleich mit Waveshares Recovery-Image
Waveshare veröffentlicht `firmware/ESP32-S3-Touch-AMOLED-2.16-FactoryOnly-260318.bin` (15.859.712 Bytes, SHA-256 `b6c403e95c6e53eb5417f3e23a0be2e6266734896962bbba1b9906ff1b67762b`) im Repo [waveshareteam/ESP32-S3-Touch-AMOLED-2.16](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16) (Commit `225a62b`). Unsere Sicherung stimmt damit überein bis auf:
- NVS (0x9000–0xCFFF): im Recovery-Image leer, auf dem Board mit UUID und Kalibrierdaten beschrieben.
- otadata (0xF000): im Recovery-Image leer, sodass dort die `factory`-App bootet. Auf dem Board wurde danach auf `ota_0` (xiaozhi) umgeschaltet. Von wem (Werksprüfung, Bedienung der factory-App), ist aus dem Image nicht ableitbar.
- Hinter 0xF20000 ist unsere Sicherung durchgehend 0xFF.

Damit sind beide Apps und die Datenpartitionen die unveränderte Auslieferung von Waveshare.

## Bewertung
Die aktive Werks-Firmware ist ein Cloud-Sprachassistent: Sobald sie ein WLAN bekommt, kontaktiert sie nach dem Quellcode-Standard `api.tenclass.net` und streamt Audio zum Cloud-Dienst. Für Kuboli (Kind, offline, Privatsphäre) wird diese Firmware vollständig ersetzt. Bis dahin dem Board **kein WLAN** geben. Die dynamische Analyse würde nur bestätigen, was die statische schon zeigt; sie ist optional und nur mit Zustimmung.
