# Analysis of the factory firmware (phase 3, step 2)

As of 2026-10-16. Basis: the flash image of 2026-10-16 (SHA-256 in [flash-restore.md](flash-restore.md)). Static analysis of the image only, offline. A dynamic analysis (traffic capture) has not been done.

## Chip security
`esptool get-security-info`: secure boot off, flash encryption off, all key blocks empty. The image is in plain text.

## Partition table (offset 0x8000)
| Name | Type/subtype | Offset | Size |
|---|---|---|---|
| nvs | data/nvs | 0x9000 | 24 KiB |
| otadata | data/ota | 0xF000 | 8 KiB |
| phy_init | data/phy | 0x11000 | 4 KiB |
| factory | app/factory | 0x20000 | 6 MiB |
| ota_0 | app/ota_0 | 0x620000 | 3 MiB |
| assets | data/0x82 (SPIFFS) | 0x920000 | 3 MiB |
| storage | data/0x82 (SPIFFS) | 0xC20000 | 3 MiB |

## Apps
| Partition | Project | Version | ESP-IDF | Build |
|---|---|---|---|---|
| factory | `phone_s3_lcd_ev_board` | 1 | v5.5.2 | 2026-03-18 15:02 |
| ota_0 | `xiaozhi` | 2.2.4 | v5.5.2 | 2026-03-18 14:34 |

**`ota_0` (xiaozhi) is the one that boots:** otadata[0] has sequence 1 with a valid CRC, otadata[1] is empty.

xiaozhi is the open source project [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) (MIT), a voice chatbot built on large language models that works with the server xiaozhi.me by default. The OTA URL found in the image is its default there (`CONFIG_OTA_URL`, [Kconfig.projbuild](https://github.com/78/xiaozhi-esp32/blob/main/main/Kconfig.projbuild)).

## Network targets (strings)
| Where | Target | Meaning |
|---|---|---|
| ota_0 | `https://api.tenclass.net/xiaozhi/ota/` | OTA and server query (cloud, China) |
| ota_0 | `https://pcn7cs20v8cr.feishu.cn/wiki/...` | documentation link (Feishu wiki), probably only shown |
| ota_0 | `http://192.168.4.1` | its own access point for the Wi-Fi setup |
| ota_0 | mentions of MQTT(S), WebSocket, UDP, Opus, "activation", `uuid`, `serial_number` | audio streaming and device activation at the cloud service |
| ota_0 | CA certificate bundle (Entrust among others) | TLS connections |
| factory | `ntp.aliyun.com`, SNTP | time sync (Alibaba Cloud) |

No embedded private keys or certificates: all PEM headers are constants of the mbedTLS parsers, with no data behind them.

## Data partitions
- **assets:** emoji images (`happy.png`, `sad.png` …), the font `font_puhui_common_30_4.bin`, `srmodels.bin` (speech recognition and wake word models), `index.json`. No URLs.
- **storage:** in use (about 0.8 MB), no recognisable content with URLs.
- **nvs** (key names checked only): `board/uuid` (device UUID for the activation), `phy/cal_*` (Wi-Fi calibration), `nvs.net80211/ap.sndchan`. **No Wi-Fi credentials** stored. So the Wi-Fi hardware and the access point had been running, but a home network was never entered.

## Comparison with Waveshare's recovery image
Waveshare publishes `firmware/ESP32-S3-Touch-AMOLED-2.16-FactoryOnly-260318.bin` (15,859,712 bytes, SHA-256 `b6c403e95c6e53eb5417f3e23a0be2e6266734896962bbba1b9906ff1b67762b`) in the repository [waveshareteam/ESP32-S3-Touch-AMOLED-2.16](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16) (commit `225a62b`). Our backup matches it except for:
- NVS (0x9000–0xCFFF): empty in the recovery image, written with the UUID and calibration data on the board.
- otadata (0xF000): empty in the recovery image, so the `factory` app boots there. On the board it was switched to `ota_0` (xiaozhi) afterwards. By whom (factory test, using the factory app) cannot be told from the image.
- Beyond 0xF20000 our backup is 0xFF throughout.

So both apps and the data partitions are Waveshare's unchanged delivery.

## Assessment
The active factory firmware is a cloud voice assistant: as soon as it gets a Wi-Fi network, it contacts `api.tenclass.net` (the default in its source code) and streams audio to the cloud service. For Kuboli (a child, offline, privacy) this firmware is replaced completely. Until then, do **not** give the board a Wi-Fi network. A dynamic analysis would only confirm what the static one shows; it is optional and only with consent.
