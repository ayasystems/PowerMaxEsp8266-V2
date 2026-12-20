# Changelog

All notable changes to this project are documented in this file (chronological order, newest version on top). Versión en español: [CHANGELOG.md](CHANGELOG.md).

Comparison between the original repository (`ayasystems/PowerMaxEsp8266`, commit `b2f17e1`) and the **`2.1.0-pio`** re-edition (`PowerMaxEsp8266-V2`).

*Author: EA4GKQ (ÁNGEL) · Co-author: GROK · Adaptation date: 2026-12-20*

---

## [2.1.2] - 2026-12-20

### Added
- OTA hardening: `ArduinoOTA.onStart` now stops WebServer, MQTT and Telnet (and HTTP `/update` disconnects MQTT/Telnet) to free contiguous heap and prevent mid-transfer OTA stalls.
- OTA recovery watchdog: `ArduinoOTA.onError` now calls `ESP.restart()` (instead of reviving `server.begin()`, which could leave port 80 closed after a network drop); the `loop` restarts the ESP if an ArduinoOTA transfer receives no progress for 30 s (`OTA_STALL_TIMEOUT_MS`) or exceeds a 3 min total cap (`OTA_MAX_DURATION_MS`); an aborted HTTP `/update` upload (`UPLOAD_FILE_ABORTED`) ends the updater and restarts the ESP so MQTT/Telnet/WebServer always come back.
- Web UI: automatic GitHub Release check once per page load, cached 24 h in `localStorage` (`pm_upd_cache`); fails silently when offline, timed out or rate-limited.
- Web UI: orange dot on the System tab and a dismissible banner (remembered per release tag in `pm_upd_dismissed`) with links to the GitHub Release and Web OTA (`/update`) when a newer version exists; the System tab update box is pre-filled.
- MQTT: optional **Domoticz MQTT Auto-Discovery compatibility mode** toggle in `/mqttconfig` (persisted in `/config.json` as `ha_domoticz_compat`). When enabled it publishes a `select` entity (`mode`) that Domoticz turns into a Selector Switch `DISARM` / `ARMHOME` / `ARMAWAY`, plus legacy `object_id` and a non-null alarm panel `name`. Disabled by default to keep pure Home Assistant 2025/2026 discovery clean (the `select` config is cleared from the broker when disabled).
  - Domoticz mode details (based on Domoticz `MQTTAutoDiscover`): `select` config at `<prefix>/select/<client>/mode/config` with plain-text retained state topic `powermax/alarm_mode` (`DISARM` / `ARMHOME` / `ARMAWAY`, no Jinja template); zone state, battery, tamper and Trouble binary sensors use flat templates (`{{ value_json.ha_active }}`, `stat_lowBattery`, `stat_tamper`, `flags_trouble`) with payload `true`/`false`; magnetic contacts always use `device_class: door` (Domoticz maps only `door` and `motion`); `alarm_control_panel` keeps the name "PowerMax Alarm" (Domoticz ignores this component).
  - New boolean field `ha_active` in `powermax/zoneN` (open contact, or motion within the last 120 s) and native integer `battery` field (`0` = low battery, `90` = OK) so Domoticz populates each zone's native `BatteryLevel` column directly without extra `zoneN_battery` sensors (legacy retained `zoneN_battery` discovery topics are cleared in Domoticz mode).
- MQTT diagnostics: added `heapFreePct` (free heap % relative to post-boot heap), `heapFrag` (heap fragmentation %), `wifiSignalPct` (0–100 %, no "RSSI" in key) and `resetReason` to `powermax/stat` and Auto-Discovery (in Domoticz mode `wifi_signal` % replaces `wifi_rssi` dBm and clears the retained `wifi_rssi` config; in Home Assistant mode `wifi_rssi` dBm is kept and `wifi_signal` is cleared).
- Docs: added Domoticz MQTT Auto-Discovery badge, feature table entry, dedicated subsection and updated MQTT topics table in `README.md` and `README.es.md`.
- Repository: new `.github/workflows/ci.yml` workflow building `nodemcuv2` and `d1_mini` on every push/PR to `main` (with CI badge in the READMEs), changelog split into `CHANGELOG.md` (Spanish) and `CHANGELOG_EN.md` (English) linked from the READMEs, and Domoticz screenshot in `docs/screenshots/domoticz-switches.png`.

### Changed
- The "Check for updates" button always queries GitHub live and refreshes the 24 h cache.
- HA/Domoticz Auto-Discovery can never be published before the panel EEPROM is parsed (`pm.isConfigParsed()`): the retained `<prefix>/status` "online" birth message no longer starts discovery early, and staggered discovery has a hard guard.
- Spanish alarm control labels: "Armado parcial", "Armado total" and "Desarmar".
- PayPal donation link (`paypal.me/ayasystems`): `.github/FUNDING.yml` (Sponsor button), badge and callout in both READMEs, top bar on the Web Flasher and an unobtrusive bar below the dashboard header translated into all 8 languages.
- Firmware version bumped to `2.1.2`.

## [2.1.1] - 2026-12-20

### Added
- Footer with GitHub repository link and ⭐ Star thank-you message in the Web UI (8 languages), sub-pages (`/mqttconfig`, `/log`, `/update`, `404`) and web flasher.
- Bilingual READMEs updated with a ⭐ Star call-to-action.

### Changed
- Firmware version simplified to `2.1.1` (no `-pio` suffix).
- **Home Assistant MQTT Auto-Discovery (2025/2026 specification)**:
  - Replaced `object_id` (deprecated in HA 2025.10 / removed in 2026.4) with domain-prefixed `default_entity_id` on all entities.
  - Enlarged `g_jsonDoc` (`StaticJsonDocument<1536>`) and `MQTT_PACKET_BUFFER_SIZE` / `MQTT_MAX_PACKET_SIZE` (`1280 B`) with an explicit `doc.overflowed()` check before serializing.
  - Subscribed to the `<prefix>/status` birth message (`online`) to automatically republish discovery and states when Home Assistant restarts.
  - Fixed `code_arm_required` and `code_disarm_required` to reflect whether `ha_code` is configured.
  - Added `supported_features` (`arm_home`, `arm_away`), `origin` block, `device.sw_version` (`FW_VERSION`), `device.configuration_url` (`http://<ip>/`), clean entity names without duplicated `"PowerMax "` (`name: null` on the main panel), `state_class: "measurement"` on WiFi RSSI, `device_class: "duration"` on Last Comm and automatic `device_class` per zone sensor type (`motion`, `smoke`, `moisture`, `gas`, `vibration`, `window`, `door`).

## [2.1.0-pio] - 2026-12-20

Initial re-edition compared with the original repository.

### Architecture and build
- **Full migration to PlatformIO** (`platformio.ini`) with pinned platform (`espressif8266@4.2.1`, Core 3.1.2) and pinned libraries (`ArduinoJson@^6.21.5`, `PubSubClient@^2.8`, `WiFiManager@^2.0.17`).
- **Modular code split**: `src/main.cpp`, `src/mqtt.cpp`, `src/fs_config.cpp`, `include/app_config.h`, `include/app_state.h` and local library `lib/pmax/`.
- **Migration from SPIFFS to LittleFS** for `/config.json` and optional `include/secrets.h` support (with `secrets.h.example` template).
- **CI/CD with GitHub Actions** (`.github/workflows/release.yml`): builds `nodemcuv2` and `d1_mini`, verifies the integrity of all i18n dictionaries and publishes binaries + `SHA256SUMS.txt` to GitHub Releases when a `v*` tag is created.

### Stability and memory (RAM)
- **Drastic reduction of static RAM** (DRAM `.data` + `.rodata` + `.bss`):
  - `DEBUG()` / `DEBUG_RAW()` migrated to `PSTR()` + `vsnprintf_P()` with fast exit when no Telnet client is connected.
  - Removed global `WiFiManager`, global `WiFiManagerParameter` objects and permanent `static` buffers in `publishTroublesIfChanged`.
  - Replaced `DynamicJsonDocument` and `String` concatenation in MQTT/HA publishing with `StaticJsonDocument`, shared static buffers and `F()` keys.
  - Fixed-size ring buffers for the internal log, panel events (24) and trouble history (12).
- **UART prioritization and network robustness**:
  - `serialHandler(&pm)` served before `server.handleClient()` in `loop()` (keeping PowerMax timings intact: `50 ms` / `10 s` / `>300 ms`).
  - `WiFi.setAutoReconnect(true)`, bounded MQTT TCP timeout (`1500 ms`) with exponential backoff, Telnet idle timeout (`10 min`) and watchdog in relay mode.
- **New health metrics** in `/sysinfo`: `heap_frag` (%) and `max_free_block` (B).

### Web UI and internationalization (i18n)
- **Modern SPA dashboard in Flash (`PROGMEM` gzip, 0 B RAM)** generated with `tools/build_webui.py`, keeping lightweight 8 s polling to prioritize stability.
- **Modular i18n system in 8 languages** (`web/i18n/`: `es`, `en`, `de`, `ru`, `tr`, `pl`, `it`, `pt-BR`), build-time selection (`--lang all` or a subset), strict key validation and `navigator.language` auto-detection with a persistent selector.
- **Sensor-type-aware labels** (`Motion/Idle` for PIR, `Open/Closed` for magnetic contacts, `Active/OK` for others).
- **Errors and Events tab** (`/events` and `/getevents`) to view active troubles, captured history and the full panel log without Telnet.
- **In-browser update check** against GitHub Releases (`PowerMaxEsp8266-V2`) with a direct link to `/update` (0 B RAM on the ESP8266).

### PowerMax protocol and MQTT
- **Original timings 100 % preserved** (`UART0 9600 8N1`, `50 ms` read, `10 s` init, `>300 ms` between commands) and backward-compatible `/status` JSON (`config` not masked).
- **Automatic panel log reading (`/getevents`)**: 30 s after PowerLink completes and every 6 hours (only while the panel is idle).
- **New MQTT topic `powermax/troubles`** (retained JSON) published whenever any active trouble changes or MQTT reconnects, ready for alerts in Node-RED / Home Assistant / Telegram.
- **Staggered Home Assistant Auto-Discovery** with `MQTT_MAX_PACKET_SIZE=1024` and LWT availability (`powermax/availability`).

### OTA
- **Dual update path**: `ArduinoOTA` (PlatformIO `espota`) and **Web OTA** at `/update` (`ESP8266HTTPUpdateServer`).
