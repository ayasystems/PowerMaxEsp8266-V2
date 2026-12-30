<div align="center">

🇬🇧 **English** | [🇪🇸 Español](README.es.md) · 📝 [Changelog](CHANGELOG_EN.md)

# 🛡️ PowerMaxEsp8266 V2

**Modern Wi-Fi, MQTT & Home Assistant Gateway for Visonic PowerMax / PowerMaster Alarm Panels on ESP8266**

[![Release](https://img.shields.io/github/v/release/ayasystems/PowerMaxEsp8266-V2?style=flat-square&logo=github&color=2563eb)](https://github.com/ayasystems/PowerMaxEsp8266-V2/releases)
[![CI](https://github.com/ayasystems/PowerMaxEsp8266-V2/actions/workflows/ci.yml/badge.svg)](https://github.com/ayasystems/PowerMaxEsp8266-V2/actions/workflows/ci.yml)
[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-10b981?style=flat-square)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-espressif8266-f59e0b?style=flat-square&logo=platformio)](platformio.ini)
[![ESP8266](https://img.shields.io/badge/ESP8266-NodeMCU%20%7C%20D1%20Mini-0ea5e9?style=flat-square&logo=espressif)](#hardware--wiring)
[![Languages](https://img.shields.io/badge/Languages-8%20Included-8b5cf6?style=flat-square)](#8-languages-included--contributing-translations)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT%20Auto--Discovery-41bdf5?style=flat-square&logo=homeassistant)](#home-assistant--mqtt)
[![Domoticz](https://img.shields.io/badge/Domoticz-MQTT%20Auto--Discovery-22c55e?style=flat-square)](#domoticz-mqtt-auto-discovery)
[![Donate with PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/ayasystems)

> 💙 **Does this project give your PowerMax a second life?** It is built and maintained in my spare time — if it brings you real value, a small donation via **[PayPal → paypal.me/ayasystems](https://paypal.me/ayasystems)** helps a lot to keep it alive, fixed and growing. Thank you! 🙏

<br>

> ### ⚡ **Flash directly from your browser in 1 click — no PlatformIO, no Python, no `esptool`!**
>
> 👉 **[Open the ESP Web Tools Flasher → https://ayasystems.github.io/PowerMaxEsp8266-V2/](https://ayasystems.github.io/PowerMaxEsp8266-V2/)**
>
> Plug your NodeMCU v2 or Wemos D1 Mini via USB in Chrome or Edge, click **Install**, and configure Wi-Fi & MQTT from the captive portal.  
> *(Forking this repo? Enable **Settings → Pages → Source: GitHub Actions** once to auto-publish your own web flasher on every `v*` release tag.)*

<br>

<img src="docs/screenshots/dashboard-desktop.png" alt="PowerMaxEsp8266 V2 Web Dashboard showing live PIR and Magnet sensors, active trouble banner, and quick arm/disarm controls" width="100%">

</div>

---

## ✨ Why PowerMaxEsp8266 V2?

Built from the ground up for **PlatformIO** and long-term **24/7 ESP8266 stability**, V2 turns your legacy Visonic PowerMax alarm into a fast, local, cloud-free smart security hub:

| Feature | What You Get |
|---|---|
| 🖥️ **Modern Responsive Web UI** | Dark-mode SPA served straight from gzipped `PROGMEM` (~20 KB flash, **0 B RAM**), auto-polling every 8 s with distinct **PIR Motion** vs **Magnet Contact** icons and badges. |
| 🌍 **8 Languages Out of the Box** | `DE`, `EN`, `ES`, `IT`, `PL`, `PT-BR`, `RU`, `TR` in modular JSON files under `web/i18n/` with automatic browser language detection and instant switching. |
| 🪨 **Rock-Solid ESP8266 Stability** | Zero dynamic heap churn: **~21 KB free heap** and **1% heap fragmentation** in continuous operation, while preserving exact Visonic PowerLink UART timings (`50 ms` / `10 s` / `>300 ms`). |
| 🏠 **Home Assistant Auto-Discovery** | Staggered MQTT discovery automatically registers the alarm control panel, every enrolled zone (door/window/motion), battery & tamper sensors, Free Heap %, Heap Fragmentation %, Reset Reason, RSSI, uptime, and LWT availability. |
| 🟢 **Domoticz MQTT Auto-Discovery** | Optional compatibility mode in `/mqttconfig` creates a native `DISARM` / `ARMHOME` / `ARMAWAY` Selector Switch, Door Contact & Motion Sensor zones with real panel names, native per-zone `BatteryLevel` (`0%` / `90%`), and `Wi-Fi Signal %` + heap diagnostics. |
| 🚨 **Real-Time Troubles & 6h Event Log** | Structured active alerts published immediately to `powermax/troubles` (`ALARM`, `TROUBLE`, `LOW_BAT`, `TAMPER`, `BYPASS`) plus automatic panel event log fetch every **6 hours** (idle-only). |
| 🕒 **NTP Panel Clock Auto-Sync** | Keeps your PowerMax internal clock accurate via SNTP so every panel event log entry has the right timestamp. |
| 🔄 **Dual OTA + Update Checker** | Built-in **Web OTA (`/update`)**, **ArduinoOTA**, and a browser-side **Check for Updates** button against GitHub Releases (zero TLS RAM overhead on the ESP8266). |
| 💾 **Zero-Recompile Config** | Persistent LittleFS config (`/config.json`) editable anytime via WiFiManager or `http://<ESP-IP>/mqttconfig`. |

---

## 📸 Screenshots Showcase

<table>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/screenshots/dashboard-desktop.png"><img src="docs/screenshots/dashboard-desktop.png" alt="Desktop Dashboard"></a>
      <p align="center"><b>Main Dashboard (Desktop)</b><br><sub>Panel state KPIs, amber trouble notice banner, one-tap Arm/Disarm controls, and live sensor cards showing <b>Motion</b> (Hallway), <b>Open</b> (Garage Door), and <b>Low Battery</b> (Kitchen Window).</sub></p>
    </td>
    <td width="50%" valign="top">
      <a href="docs/screenshots/events-desktop.png"><img src="docs/screenshots/events-desktop.png" alt="Errors & Event Log"></a>
      <p align="center"><b>Errors, Troubles & Panel Event Log</b><br><sub>Live active troubles (<code>TROUBLE</code>, <code>LOW_BAT</code>), captured trouble history, and decoded chronological PowerMax internal event log with on-demand fetch.</sub></p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/screenshots/system-desktop.png"><img src="docs/screenshots/system-desktop.png" alt="System Diagnostics & OTA"></a>
      <p align="center"><b>System Diagnostics & OTA Maintenance</b><br><sub>Live heap fragmentation (1%), max contiguous block, Wi-Fi RSSI, MQTT broker status, Web OTA button, NTP clock sync, and one-click GitHub Release update checker.</sub></p>
    </td>
    <td width="50%" valign="top">
      <p align="center"><a href="docs/screenshots/dashboard-mobile.png"><img src="docs/screenshots/dashboard-mobile.png" alt="Mobile Responsive View" width="260"></a></p>
      <p align="center"><b>Mobile Responsive Layout</b><br><sub>Clean single-column layout designed for phones — arm/disarm and check every door, window, and PIR sensor on the go.</sub></p>
    </td>
  </tr>
</table>

---

## 📦 Example Payloads (Sensors, Events & Troubles)

See how clean and automation-ready the JSON outputs are right out of the box:

<details open>
<summary><b>1. Sensors & Panel Status — <code>GET /status</code></b> (PIR Motion, Magnet Open & Low Battery)</summary>

```json
{
  "panelTypeStr": "PowerMax Pro",
  "stat_str": "Disarmed",
  "flags_ready": true,
  "flags_trouble": true,
  "lastCom": 2,
  "enroled_zones": [
    {
      "zone_id": 3,
      "zoneName": "Hallway",
      "sensorType": "Motion",
      "zoneTypeStr": "Interior-Follow",
      "sensorMake": "Visonic Next MCW",
      "stat_doorOpen": true,
      "stat_lowBattery": false,
      "stat_tamper": false,
      "lastEventStr": "Violated (Motion)",
      "lastEventAge": 12
    },
    {
      "zone_id": 4,
      "zoneName": "Garage Door",
      "sensorType": "Magnet",
      "zoneTypeStr": "Interior",
      "sensorMake": "Visonic MCT-302",
      "stat_doorOpen": true,
      "stat_lowBattery": false,
      "stat_tamper": false,
      "lastEventStr": "Open",
      "lastEventAge": 85
    },
    {
      "zone_id": 5,
      "zoneName": "Kitchen Window",
      "sensorType": "Magnet",
      "zoneTypeStr": "Perimeter",
      "sensorMake": "Visonic MCT-302",
      "stat_doorOpen": false,
      "stat_lowBattery": true,
      "stat_tamper": false,
      "lastEventStr": "Low Battery",
      "lastEventAge": 615
    }
  ]
}
```

</details>

<details>
<summary><b>2. Panel Event Log & Trouble History — <code>GET /events</code></b></summary>

```json
{
  "flags_trouble": true,
  "flags_alertInMemory": false,
  "flags_bypasOn": false,
  "last_fetch_age_s": 142,
  "active_troubles": [
    {
      "code": "TROUBLE",
      "severity": "warning",
      "title": "Panel trouble flag active",
      "detail": "Check panel event log (AC power, telephone line, panel battery or RF supervision)."
    },
    {
      "code": "LOW_BAT",
      "severity": "warning",
      "title": "Sensor low battery",
      "detail": "Zone 5 (Kitchen Window)"
    }
  ],
  "trouble_history": [
    { "time": "2026-12-20 19:32:03", "zone_id": 5, "zone": "Kitchen Window", "event": "Low Battery" },
    { "time": "2026-12-20 14:18:45", "zone_id": 0, "zone": "System", "event": "Line Failure" }
  ],
  "event_log": [
    { "num": 1, "total": 25, "time": "20/12/2026 19:40:00", "source": "System", "event": "Panel clock auto-synced via NTP" },
    { "num": 2, "total": 25, "time": "20/12/2026 19:32:03", "source": "Zone 5 (Kitchen Window)", "event": "Low Battery" },
    { "num": 3, "total": 25, "time": "20/12/2026 19:28:14", "source": "Zone 4 (Garage Door)", "event": "Open" },
    { "num": 4, "total": 25, "time": "20/12/2026 18:15:42", "source": "User 1", "event": "Disarmed" }
  ]
}
```

</details>

<details>
<summary><b>3. Real-Time Trouble Alerts — MQTT Topic <code>powermax/troubles</code></b> (Retained)</summary>

```json
{
  "flags_trouble": true,
  "flags_alertInMemory": false,
  "count": 2,
  "items": [
    {
      "code": "TROUBLE",
      "severity": "warning",
      "title": "Panel trouble flag active",
      "detail": "Check panel event log (AC power, telephone line, panel battery or RF supervision)."
    },
    {
      "code": "LOW_BAT",
      "severity": "warning",
      "title": "Sensor low battery",
      "detail": "Zone 5 (Kitchen Window)"
    }
  ]
}
```

</details>

---

## 🔌 Hardware & Wiring

Compatible with **Visonic PowerMax, PowerMax+, PowerMax Pro, PowerMax Complete, PowerMax Express** and **PowerMaster** panels equipped with the internal **PowerLink / RS-232** TTL header (3.3 V logic, `9600 8N1`).

| ESP8266 (NodeMCU v2 / Wemos D1 Mini) | Visonic PowerLink Header | Notes |
|---|---|---|
| **TX (GPIO1 / UART0 TX)** | **RX** | 3.3 V TTL serial to panel |
| **RX (GPIO3 / UART0 RX)** | **TX** | 3.3 V TTL serial from panel |
| **GND** | **GND** | Common ground |
| **5 V / VIN** *(or external 5 V USB)* | **3.75 V / 12 V via buck converter** | Use a regulated 5 V supply (or step-down buck from panel 12 V) |

<p align="center">
  <img src="https://github.com/ayasystems/PowerMaxEsp8266/raw/master/powermax_pinout.JPG" alt="Visonic PowerMax PowerLink Pinout" width="600">
</p>

> ⚠️ **Important:** Because UART0 (`TX/RX`) is shared between the USB bridge and the PowerMax panel, disconnect the panel header when flashing over USB — after the first flash, use **Web OTA (`/update`)** or **ArduinoOTA** without ever unplugging a wire.

---

## 🚀 Quick Start

### Option 1 — 1-Click Browser Flasher (Recommended)
1. Connect your **NodeMCU v2** or **Wemos D1 Mini** via USB (install CH340/CP2102 driver if the COM port does not appear).
2. Open **[https://ayasystems.github.io/PowerMaxEsp8266-V2/](https://ayasystems.github.io/PowerMaxEsp8266-V2/)** in Chrome or Edge.
3. Select your board and click **Install**.
4. Connect to the `EspPowerMax` Wi-Fi AP to enter your Wi-Fi & MQTT credentials (saved persistently to LittleFS `/config.json`).
5. Wire the ESP8266 to the PowerMax PowerLink header and open `http://<ESP-IP>/`.

### Option 2 — Build & Flash with PlatformIO
All dependencies (`espressif8266@4.2.1`, `ArduinoJson@^6.21.5`, `PubSubClient@^2.8`, `WiFiManager@^2.0.17`) are pinned in `platformio.ini`.

```bash
git clone https://github.com/ayasystems/PowerMaxEsp8266-V2.git
cd PowerMaxEsp8266-V2

# Optional: pre-seed Wi-Fi & MQTT credentials (ignored by Git)
cp include/secrets.h.example include/secrets.h

# Build for NodeMCU v2 or Wemos D1 Mini
pio run -e nodemcuv2
pio run -e d1_mini

# Flash via USB
pio run -e nodemcuv2 -t upload

# Subsequent flashes over Wi-Fi (ArduinoOTA)
pio run -e nodemcuv2_ota -t upload --upload-port 192.168.1.50
```

Pre-built `.bin` binaries and `SHA256SUMS.txt` are also published on every tag in **[GitHub Releases](https://github.com/ayasystems/PowerMaxEsp8266-V2/releases)** for direct upload via **System → Update Firmware (`/update`)**.

---

## 🏠 Home Assistant & MQTT

Once connected to your broker, **Home Assistant MQTT Auto-Discovery** automatically creates (the discovery topic prefix, `homeassistant` by default, is editable from the `/mqttconfig` web page; leave it blank to disable discovery):
- **Alarm Control Panel** (`disarmed`, `arming`, `pending`, `armed_home`, `armed_away`, `triggered`)
- **Binary Sensors** for every enrolled zone (door/window/motion, low battery, tamper)
- **Diagnostic Sensors** (Wi-Fi RSSI, Free Heap %, Heap Fragmentation %, Reset Reason, Uptime, Last Comm, Panel Trouble, Panel Not Ready, Panel State)

Works equally seamlessly with **Domoticz**, **Node-RED**, **OpenHAB**, or **Telegram** alert flows!

### Domoticz MQTT Auto-Discovery

<p align="center"><a href="docs/screenshots/domoticz-switches.png"><img src="docs/screenshots/domoticz-switches.png" alt="Domoticz Switches tab with PowerMax zones, DISARM/ARMHOME/ARMAWAY selector and low-battery warning" width="100%"></a></p>

Enable the optional **Domoticz compatibility mode** checkbox in `/mqttconfig` (disabled by default to keep pure Home Assistant 2025/2026 discovery clean). When enabled, discovery adapts automatically to Domoticz's `MQTTAutoDiscover` hardware:

- **Alarm Selector Switch**: creates a `select` entity (`DISARM` / `ARMHOME` / `ARMAWAY`) backed by the plain-text retained topic `powermax/alarm_mode` and commands to `powermax/command`.
- **Zone Sensors with Native Battery**: creates **Door Contact** (`door`) and **Motion Sensor** (`motion`) devices using your real PowerMax zone names and populates each sensor's native `BatteryLevel` column (`0%` = low battery, `90%` = OK) directly from `powermax/zone<N>` without creating extra battery switches.
- **Diagnostics**: publishes `Free Heap %`, `Heap Fragmentation %`, `Wi-Fi Signal %` (0–100 %, replacing `dBm` RSSI which Domoticz discards), `Reset Reason`, `Uptime`, `Last Comm`, `Status`, `Trouble`, and `Not Ready`.

> **Tip:** Domoticz only assigns device names and subtypes when a device is first created. If you are switching modes or upgrading from an older firmware, delete the old PowerMax devices in Domoticz first so auto-discovery recreates them cleanly with their real names and icons.

### Published Topics (ESP → Broker)

| Topic | Retained | Description |
|---|---|---|
| `powermax/availability` | Yes (LWT) | `online` / `offline` |
| `powermax/alarm_state` | Yes | Home Assistant state (`disarmed`, `armed_home`, `armed_away`, `triggered`, …) |
| `powermax/alarm_mode` | Yes | Plain-text mode for Domoticz Selector Switch (`DISARM`, `ARMHOME`, `ARMAWAY`) |
| `powermax/stat` | Yes | Panel state, `lastCom`, `uptime`, `freeHeap`, `heapFreePct`, `heapFrag`, `wifiRSSI`, `wifiSignalPct`, `resetReason` |
| `powermax/flags` | Yes | Panel status flags (`flags_ready`, `flags_trouble`, `flags_alertInMemory`, `flags_bypasOn`, `flags_alarmEvent`) |
| `powermax/zone` & `powermax/zone<N>` | Yes | Per-zone JSON (`stat_doorOpen`, `stat_lowBattery`, `battery`, `ha_active`, `stat_tamper`, `stat_bypased`, `lastEventStr`) |
| `powermax/system` | Yes | State transition events (`ARMED`, `DISARMED`, `ALARMSTARTED`, `ALARMCANCELLED`) |
| `powermax/troubles` | Yes | Structured active trouble list (`ALARM`, `TROUBLE`, `ALERT_MEM`, `TRIPPED`, `LOW_BAT`, `TAMPER`, `BYPASS`) |

### Subscribed Topic (Broker → ESP)

| Topic | Accepted Payloads | Acknowledgement |
|---|---|---|
| `powermax/command` | `ARMHOME`, `ARMAWAY`, `DISARM`, `STATUS`, `REBOOT` | Publishes JSON confirmation to `powermax/command_ack` |

---

## 🌐 HTTP REST API & Debug Telnet

| Endpoint | Method | Description |
|---|---|---|
| `/` | `GET` | Responsive Web UI SPA (gzip `PROGMEM`) |
| `/status` | `GET` | Full panel status & enrolled zones JSON |
| `/sysinfo` | `GET` | ESP8266 diagnostics (version, uptime, heap, `heap_frag`, `max_free_block`, RSSI, MQTT) |
| `/events` | `GET` | Active troubles, captured trouble history & decoded panel event log JSON |
| `/getevents` | `GET` | Triggers an on-demand PowerLink dump of the panel's internal event log |
| `/log` / `/log?format=json` | `GET` | Internal ESP8266 gateway log (HTML or JSON) |
| `/armhome`, `/armaway`, `/disarm` | `GET` | Quick arm/disarm actions |
| `/time` | `GET` | Syncs the PowerMax panel clock from SNTP |
| `/mqttconfig` | `GET` / `POST` | Web form to configure MQTT broker & Home Assistant code |
| `/wm` | `GET` | Starts the WiFiManager captive portal on demand |
| `/update` | `GET` / `POST` | Web OTA firmware upload |
| `/reboot` | `GET` | Reboots the ESP8266 |
| `/zonenames` | `GET` | Diagnostic: full zone-name table in hex and decoded UTF-8, plus panel model, EPROM and active panel language |

> 🛠️ **Telnet Debug Console (Port 23):** Connect via `telnet <ESP-IP> 23` for live logs and interactive diagnostic commands (type `?` for help; auto-disconnects after 10 minutes of inactivity).

**Panel language (zone names):** `/mqttconfig` has a *Panel language (zone names)* selector, stored as `panel_lang` in `/config.json`. `auto` (default) applies the Swedish control-code table only when the downloaded names look Swedish; `sv` forces that table; `generic` treats high bytes as Latin-1 and unknown control codes as `?`. Older configs load as `auto`. Saving republishes MQTT discovery. `GET /zonenames` shows the raw name table for diagnosis (zone names only).

---

## 🌍 8 Languages Included & Contributing Translations

The Web UI ships with **8 complete languages** compiled into a single compact gzip bundle:

| Code | Language | File |
|---|---|---|
| `de` | Deutsch | [`web/i18n/de.json`](web/i18n/de.json) |
| `en` | English | [`web/i18n/en.json`](web/i18n/en.json) |
| `es` | Español | [`web/i18n/es.json`](web/i18n/es.json) |
| `it` | Italiano | [`web/i18n/it.json`](web/i18n/it.json) |
| `pl` | Polski | [`web/i18n/pl.json`](web/i18n/pl.json) |
| `pt-BR` | Português (Brasil) | [`web/i18n/pt-BR.json`](web/i18n/pt-BR.json) |
| `ru` | Русский | [`web/i18n/ru.json`](web/i18n/ru.json) |
| `tr` | Türkçe | [`web/i18n/tr.json`](web/i18n/tr.json) |

### Want to add your language? (3 easy steps)
1. Copy `web/i18n/en.json` to `web/i18n/<your-code>.json` (e.g., `fr.json`) and translate the values.
2. Run `python3 tools/build_webui.py --lang all` (the script automatically validates that every key matches `en.json`, or pass `--lang en,fr` for a custom subset).
3. Open a Pull Request — or submit your translated JSON using the **[New Translation Issue Template](.github/ISSUE_TEMPLATE/new_translation.yml)**!

---

## ⭐ Support the Project

If PowerMaxEsp8266 V2 helped you or gave your Visonic alarm a second life, please **[give the repository a ⭐ Star on GitHub](https://github.com/ayasystems/PowerMaxEsp8266-V2)**. It costs nothing, takes one click, and is the best way to say thanks for the work and help others discover the project. 🙏

---

## 🙏 Credits & License

- **Author:** **EA4GKQ (ÁNGEL)**
- **Co-author:** **GROK**
- **Original Foundations:** Based on the `pmax` library by [irekzielinski/PowerMaxAlarm](https://github.com/irekzielinski/PowerMaxAlarm) and the original [ayasystems/PowerMaxEsp8266](https://github.com/ayasystems/PowerMaxEsp8266) project.
- **License:** Distributed under the **GNU General Public License v3.0 (GPL-3.0)**. See [LICENSE](LICENSE) for full details.

<div align="center">
  <sub>If PowerMaxEsp8266 V2 gave your Visonic alarm a second life, consider giving this repo a ⭐!</sub>
</div>
