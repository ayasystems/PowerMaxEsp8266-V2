<div align="center">

[🇬🇧 English](README.md) | 🇪🇸 **Español** · 📝 [Historial de cambios](CHANGELOG.md)

# 🛡️ PowerMaxEsp8266 V2

**Gateway Wi-Fi, MQTT y Home Assistant moderno para centrales de alarma Visonic PowerMax / PowerMaster sobre ESP8266**

[![Release](https://img.shields.io/github/v/release/ayasystems/PowerMaxEsp8266-V2?style=flat-square&logo=github&color=2563eb)](https://github.com/ayasystems/PowerMaxEsp8266-V2/releases)
[![CI](https://github.com/ayasystems/PowerMaxEsp8266-V2/actions/workflows/ci.yml/badge.svg)](https://github.com/ayasystems/PowerMaxEsp8266-V2/actions/workflows/ci.yml)
[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-10b981?style=flat-square)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-espressif8266-f59e0b?style=flat-square&logo=platformio)](platformio.ini)
[![ESP8266](https://img.shields.io/badge/ESP8266-NodeMCU%20%7C%20D1%20Mini-0ea5e9?style=flat-square&logo=espressif)](#hardware-y-conexionado)
[![Languages](https://img.shields.io/badge/Idiomas-8%20Incluidos-8b5cf6?style=flat-square)](#8-idiomas-incluidos-y-cómo-contribuir-traducciones)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT%20Auto--Discovery-41bdf5?style=flat-square&logo=homeassistant)](#home-assistant-y-mqtt)
[![Domoticz](https://img.shields.io/badge/Domoticz-MQTT%20Auto--Discovery-22c55e?style=flat-square)](#domoticz-mqtt-auto-discovery)
[![Donar con PayPal](https://img.shields.io/badge/Donar-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/ayasystems)

> 💙 **¿Este proyecto le ha dado una nueva vida a tu PowerMax?** Lo desarrollo y mantengo en mi tiempo libre: si de verdad te aporta valor, un pequeño donativo por **[PayPal → paypal.me/ayasystems](https://paypal.me/ayasystems)** ayuda muchísimo a seguir mejorándolo y manteniéndolo. ¡Gracias! 🙏

<br>

> ### ⚡ **Flashea directamente desde el navegador en 1 clic — sin PlatformIO, sin Python y sin `esptool`**
>
> 👉 **[Abrir el flasheador web ESP Web Tools → https://ayasystems.github.io/PowerMaxEsp8266-V2/](https://ayasystems.github.io/PowerMaxEsp8266-V2/)**
>
> Conecta tu NodeMCU v2 o Wemos D1 Mini por USB en Chrome o Edge, pulsa **Instalar** y configura Wi-Fi y MQTT desde el portal cautivo.  
> *(¿Vas a hacer fork del repo? Activa una sola vez **Settings → Pages → Source: GitHub Actions** para publicar tu propio flasheador en cada tag `v*`.)*

<br>

<img src="docs/screenshots/dashboard-desktop.png" alt="Panel Web PowerMaxEsp8266 V2 mostrando sensores PIR y magnéticos en vivo, aviso de avería y controles rápidos de armado y desarmado" width="100%">

</div>

---

## ✨ ¿Por qué PowerMaxEsp8266 V2?

Reconstruido desde cero para **PlatformIO** con foco absoluto en estabilidad **24/7 en ESP8266**, la V2 convierte tu central Visonic PowerMax en una alarma inteligente, rápida, 100 % local y sin nube:

| Característica | Qué obtienes |
|---|---|
| 🖥️ **Dashboard Web moderno y responsive** | SPA en modo oscuro servida desde `PROGMEM` en gzip (~20 KB de flash, **0 B de RAM**), actualización automática cada 8 s e iconos/estados diferenciados para sensores **PIR (Movimiento)** y **Magnéticos (Puertas/Ventanas)**. |
| 🌍 **8 idiomas incluidos de serie** | `DE`, `EN`, `ES`, `IT`, `PL`, `PT-BR`, `RU`, `TR` en archivos JSON modulares bajo `web/i18n/`, con autodetección del idioma del navegador y cambio instantáneo. |
| 🪨 **Estabilidad a prueba de roca en ESP8266** | Sin fragmentación dinámica: **~21 KB de heap libre** y **1 % de fragmentación** en operación continua, respetando al milisegundo los tiempos PowerLink de Visonic (`50 ms` / `10 s` / `>300 ms`). |
| 🏠 **Home Assistant Auto-Discovery** | Descubrimiento MQTT escalonado que registra automáticamente el panel de alarma, cada zona enrolada (puerta/ventana/movimiento), batería baja, tamper, Free Heap %, Fragmentación %, Reset Reason, RSSI, uptime y disponibilidad LWT. |
| 🟢 **Domoticz MQTT Auto-Discovery** | Modo de compatibilidad opcional en `/mqttconfig` que crea un Selector Switch nativo (`DISARM` / `ARMHOME` / `ARMAWAY`), sensores de puerta y movimiento con los nombres reales de la central, `BatteryLevel` nativo por zona (`0%` / `90%`) y diagnósticos (`Wi-Fi Signal %`, heap y motivo de reinicio). |
| 🚨 **Averías en tiempo real y log cada 6 h** | Alertas estructuradas al instante en `powermax/troubles` (`ALARM`, `TROUBLE`, `LOW_BAT`, `TAMPER`, `BYPASS`) + lectura automática del log interno de la central cada **6 horas** (solo en reposo). |
| 🕒 **Sincronización horaria NTP automática** | Mantiene el reloj interno de la PowerMax siempre en hora por SNTP para que cada evento del historial tenga la fecha y hora exactas. |
| 🔄 **Doble OTA + Comprobador de versiones** | **Web OTA (`/update`)**, **ArduinoOTA** y botón **Comprobar actualizaciones** contra GitHub Releases desde el navegador (0 B de overhead TLS en el ESP8266). |
| 💾 **Configuración sin recompilar** | Configuración persistente en LittleFS (`/config.json`) editable en cualquier momento desde WiFiManager o `http://<IP-ESP>/mqttconfig`. |

---

## 📸 Galería de capturas

<table>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/screenshots/dashboard-desktop.png"><img src="docs/screenshots/dashboard-desktop.png" alt="Dashboard de escritorio"></a>
      <p align="center"><b>Panel principal (Escritorio)</b><br><sub>Indicadores de estado, banner ámbar de aviso de avería, controles rápidos Armar/Desarmar y tarjetas de sensores en vivo con <b>Movimiento</b> (Hallway), <b>Abierta</b> (Garage Door) y <b>Batería baja</b> (Kitchen Window).</sub></p>
    </td>
    <td width="50%" valign="top">
      <a href="docs/screenshots/events-desktop.png"><img src="docs/screenshots/events-desktop.png" alt="Errores y Log de eventos"></a>
      <p align="center"><b>Errores, Averías y Log de eventos de la central</b><br><sub>Averías activas en vivo (<code>TROUBLE</code>, <code>LOW_BAT</code>), historial de incidencias capturadas y registro cronológico decodificado de la PowerMax con lectura bajo demanda.</sub></p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <a href="docs/screenshots/system-desktop.png"><img src="docs/screenshots/system-desktop.png" alt="Diagnóstico de sistema y OTA"></a>
      <p align="center"><b>Diagnóstico del sistema y Mantenimiento OTA</b><br><sub>Fragmentación de heap (1 %), bloque contiguo máximo, RSSI Wi-Fi, estado del broker MQTT, botón de Web OTA, sincronización NTP y comprobador de versiones en GitHub Releases.</sub></p>
    </td>
    <td width="50%" valign="top">
      <p align="center"><a href="docs/screenshots/dashboard-mobile.png"><img src="docs/screenshots/dashboard-mobile.png" alt="Vista móvil responsive" width="260"></a></p>
      <p align="center"><b>Vista móvil responsive</b><br><sub>Diseño limpio en una columna pensado para el teléfono: arma, desarma y revisa cada puerta, ventana o sensor PIR desde cualquier lugar.</sub></p>
    </td>
  </tr>
</table>

---

## 📦 Ejemplos de payloads (Sensores, Eventos y Averías)

Así de limpios y listos para automatizar salen los JSON directamente desde el ESP8266:

<details open>
<summary><b>1. Sensores y estado de la central — <code>GET /status</code></b> (PIR en movimiento, Magnético abierto y Batería baja)</summary>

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
<summary><b>2. Log de eventos e historial de averías — <code>GET /events</code></b></summary>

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
<summary><b>3. Alertas de averías en tiempo real — Topic MQTT <code>powermax/troubles</code></b> (Retenido)</summary>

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

## 🔌 Hardware y conexionado

Compatible con centrales **Visonic PowerMax, PowerMax+, PowerMax Pro, PowerMax Complete, PowerMax Express** y **PowerMaster** equipadas con el puerto serie interno **PowerLink / RS-232** TTL (niveles 3,3 V, `9600 8N1`).

| ESP8266 (NodeMCU v2 / Wemos D1 Mini) | Conector PowerLink Visonic | Notas |
|---|---|---|
| **TX (GPIO1 / UART0 TX)** | **RX** | Serie TTL 3,3 V hacia la central |
| **RX (GPIO3 / UART0 RX)** | **TX** | Serie TTL 3,3 V desde la central |
| **GND** | **GND** | Masa común |
| **5 V / VIN** *(o USB 5 V externo)* | **3,75 V / 12 V con reductor buck** | Usa alimentación regulada de 5 V (o convertidor buck desde los 12 V del panel) |

<p align="center">
  <img src="https://github.com/ayasystems/PowerMaxEsp8266/raw/master/powermax_pinout.JPG" alt="Pinout PowerLink Visonic PowerMax" width="600">
</p>

> ⚠️ **Importante:** Como UART0 (`TX/RX`) se comparte entre el puente USB y la central PowerMax, desconecta la alarma al flashear por USB. Tras el primer flasheo, actualiza siempre por **Web OTA (`/update`)** o **ArduinoOTA** sin volver a tocar un cable.

---

## 🚀 Inicio rápido

### Opción 1 — Flasheador web en 1 clic (Recomendado)
1. Conecta tu **NodeMCU v2** o **Wemos D1 Mini** por USB (instala el driver CH340/CP2102 si no aparece el puerto COM).
2. Abre **[https://ayasystems.github.io/PowerMaxEsp8266-V2/](https://ayasystems.github.io/PowerMaxEsp8266-V2/)** en Chrome o Edge.
3. Elige tu placa y pulsa **Instalar**.
4. Conéctate al punto de acceso Wi-Fi `EspPowerMax` para introducir tus credenciales Wi-Fi y MQTT (se guardan en LittleFS `/config.json`).
5. Conecta el ESP8266 al puerto PowerLink de la central y abre `http://<IP-ESP>/`.

### Opción 2 — Compilar y flashear con PlatformIO
Todas las dependencias (`espressif8266@4.2.1`, `ArduinoJson@^6.21.5`, `PubSubClient@^2.8`, `WiFiManager@^2.0.17`) están fijadas en `platformio.ini`.

```bash
git clone https://github.com/ayasystems/PowerMaxEsp8266-V2.git
cd PowerMaxEsp8266-V2

# Opcional: precargar credenciales Wi-Fi y MQTT (ignorado en Git)
cp include/secrets.h.example include/secrets.h

# Compilar para NodeMCU v2 o Wemos D1 Mini
pio run -e nodemcuv2
pio run -e d1_mini

# Subir por USB
pio run -e nodemcuv2 -t upload

# Siguientes subidas por Wi-Fi (ArduinoOTA)
pio run -e nodemcuv2_ota -t upload --upload-port 192.168.1.50
```

También se publican binarios `.bin` precompilados y `SHA256SUMS.txt` en cada etiqueta dentro de **[GitHub Releases](https://github.com/ayasystems/PowerMaxEsp8266-V2/releases)** para subirlos directamente desde **Sistema → Actualizar Firmware (`/update`)**.

---

## 🏠 Home Assistant y MQTT

En cuanto se conecta a tu broker, **Home Assistant MQTT Auto-Discovery** crea automáticamente (el prefijo del topic de descubrimiento, `homeassistant` por defecto, se edita desde la página web `/mqttconfig`; déjalo vacío para desactivarlo):
- **Panel de control de alarma** (`disarmed`, `arming`, `pending`, `armed_home`, `armed_away`, `triggered`)
- **Sensores binarios** para cada zona enrolada (puerta/ventana/movimiento, batería baja y tamper)
- **Sensores de diagnóstico** (RSSI Wi-Fi, Free Heap %, Fragmentación de Heap %, Motivo de reinicio, Uptime, Última comunicación, Avería de central, No lista, Estado)

También es 100 % compatible con **Domoticz**, **Node-RED**, **OpenHAB** o flujos de alertas por **Telegram**.

### Domoticz MQTT Auto-Discovery

<p align="center"><a href="docs/screenshots/domoticz-switches.png"><img src="docs/screenshots/domoticz-switches.png" alt="Pestaña Interruptores de Domoticz con zonas PowerMax, selector DISARM/ARMHOME/ARMAWAY y aviso de batería baja" width="100%"></a></p>

Activa la casilla opcional **Modo compatibilidad Domoticz** en `/mqttconfig` (desactivada por defecto para mantener limpio el descubrimiento nativo de Home Assistant 2025/2026). Al activarla, el auto-discovery se adapta automáticamente al hardware `MQTTAutoDiscover` de Domoticz:

- **Selector Switch de alarma**: crea una entidad `select` (`DISARM` / `ARMHOME` / `ARMAWAY`) sobre el topic plano retenido `powermax/alarm_mode` y envía los comandos a `powermax/command`.
- **Zonas con batería nativa**: crea sensores de **Contacto de puerta** (`door`) y **Movimiento** (`motion`) con los nombres reales de tu central PowerMax y rellena la columna nativa `BatteryLevel` de cada sensor (`0%` = batería baja, `90%` = OK) directamente desde `powermax/zone<N>`, sin crear interruptores extra de batería.
- **Diagnósticos**: publica `Free Heap %`, `Heap Fragmentation %`, `Wi-Fi Signal %` (0–100 %, sustituyendo el RSSI en `dBm` que Domoticz descarta), `Reset Reason`, `Uptime`, `Last Comm`, `Status`, `Trouble` y `Not Ready`.

> **Consejo:** Domoticz solo asigna el nombre y el icono del dispositivo la primera vez que lo crea. Si cambias de modo o actualizas desde una versión anterior, borra antes los dispositivos antiguos de PowerMax en Domoticz para que el auto-discovery los regenere limpios con sus nombres e iconos reales.

### Topics publicados (ESP → Broker)

| Topic | Retenido | Descripción |
|---|---|---|
| `powermax/availability` | Sí (LWT) | `online` / `offline` |
| `powermax/alarm_state` | Sí | Estado Home Assistant (`disarmed`, `armed_home`, `armed_away`, `triggered`, …) |
| `powermax/alarm_mode` | Sí | Modo en texto plano para Selector Switch de Domoticz (`DISARM`, `ARMHOME`, `ARMAWAY`) |
| `powermax/stat` | Sí | Estado de la central, `lastCom`, `uptime`, `freeHeap`, `heapFreePct`, `heapFrag`, `wifiRSSI`, `wifiSignalPct`, `resetReason` |
| `powermax/flags` | Sí | Banderas de estado (`flags_ready`, `flags_trouble`, `flags_alertInMemory`, `flags_bypasOn`, `flags_alarmEvent`) |
| `powermax/zone` y `powermax/zone<N>` | Sí | JSON detallado por zona (`stat_doorOpen`, `stat_lowBattery`, `battery`, `ha_active`, `stat_tamper`, `stat_bypased`, `lastEventStr`) |
| `powermax/system` | Sí | Eventos de transición (`ARMED`, `DISARMED`, `ALARMSTARTED`, `ALARMCANCELLED`) |
| `powermax/troubles` | Sí | Lista estructurada de averías activas (`ALARM`, `TROUBLE`, `ALERT_MEM`, `TRIPPED`, `LOW_BAT`, `TAMPER`, `BYPASS`) |

### Topic suscrito (Broker → ESP)

| Topic | Comandos aceptados | Confirmación |
|---|---|---|
| `powermax/command` | `ARMHOME`, `ARMAWAY`, `DISARM`, `STATUS`, `REBOOT` | Publica confirmación JSON en `powermax/command_ack` |

---

## 🌐 API REST HTTP y consola Telnet

| Ruta | Método | Descripción |
|---|---|---|
| `/` | `GET` | Dashboard Web SPA responsive (gzip `PROGMEM`) |
| `/status` | `GET` | Estado completo de la central y zonas enroladas en JSON |
| `/sysinfo` | `GET` | Diagnóstico ESP8266 (versión, uptime, heap, `heap_frag`, `max_free_block`, RSSI, MQTT) |
| `/events` | `GET` | Averías activas, historial capturado y log de eventos de la central en JSON |
| `/getevents` | `GET` | Solicita a la central el volcado de su log interno por PowerLink |
| `/log` / `/log?format=json` | `GET` | Log interno del gateway ESP8266 (HTML o JSON) |
| `/armhome`, `/armaway`, `/disarm` | `GET` | Acciones rápidas de armado y desarmado |
| `/time` | `GET` | Sincroniza la hora de la central PowerMax desde SNTP |
| `/mqttconfig` | `GET` / `POST` | Formulario web para configurar broker MQTT y código HA |
| `/wm` | `GET` | Lanza el portal cautivo WiFiManager bajo demanda |
| `/update` | `GET` / `POST` | Actualización de firmware Web OTA |
| `/reboot` | `GET` | Reinicia el ESP8266 |
| `/zonenames` | `GET` | Diagnóstico: tabla completa de nombres de zona en hexadecimal y UTF-8 decodificado, con modelo, EPROM e idioma activo de la central |

> 🛠️ **Consola Telnet de depuración (Puerto 23):** Conéctate mediante `telnet <IP-ESP> 23` para ver logs en vivo y ejecutar comandos de diagnóstico (escribe `?` para ayuda; se desconecta automáticamente tras 10 minutos de inactividad).

**Idioma de la central (nombres de zona):** en `/mqttconfig` está el selector *Idioma de la central (nombres de zona)*, guardado como `panel_lang` en `/config.json`. `auto` (por defecto) aplica la tabla sueca de códigos de control solo si los nombres descargados parecen suecos; `sv` fuerza esa tabla; `generic` trata los bytes altos como Latin-1 y los controles desconocidos como `?`. Las configuraciones antiguas quedan en `auto`. Al guardar se vuelve a publicar el discovery MQTT. `GET /zonenames` muestra la tabla cruda de nombres para diagnóstico (solo nombres de zona).

---

## 🌍 8 idiomas incluidos y cómo contribuir traducciones

La interfaz web incluye **8 idiomas completos** compilados en un único paquete gzip compacto:

| Código | Idioma | Archivo |
|---|---|---|
| `de` | Deutsch | [`web/i18n/de.json`](web/i18n/de.json) |
| `en` | English | [`web/i18n/en.json`](web/i18n/en.json) |
| `es` | Español | [`web/i18n/es.json`](web/i18n/es.json) |
| `it` | Italiano | [`web/i18n/it.json`](web/i18n/it.json) |
| `pl` | Polski | [`web/i18n/pl.json`](web/i18n/pl.json) |
| `pt-BR` | Português (Brasil) | [`web/i18n/pt-BR.json`](web/i18n/pt-BR.json) |
| `ru` | Русский | [`web/i18n/ru.json`](web/i18n/ru.json) |
| `tr` | Türkçe | [`web/i18n/tr.json`](web/i18n/tr.json) |

### ¿Quieres añadir tu idioma? (3 pasos sencillos)
1. Copia `web/i18n/en.json` a `web/i18n/<tu-codigo>.json` (por ejemplo, `fr.json`) y traduce los valores.
2. Ejecuta `python3 tools/build_webui.py --lang all` (el script valida automáticamente que todas las claves coincidan con `en.json`, o usa `--lang es,en` para un subconjunto).
3. Abre una Pull Request — o envía tu JSON traducido con la plantilla **[New Translation](.github/ISSUE_TEMPLATE/new_translation.yml)**.

---

## ⭐ Apoya el proyecto

Si PowerMaxEsp8266 V2 te ha sido útil o le ha dado una segunda vida a tu alarma Visonic, por favor **[dale una ⭐ estrella al repositorio en GitHub](https://github.com/ayasystems/PowerMaxEsp8266-V2)**. No cuesta nada, es un solo clic y es la mejor forma de agradecer el trabajo y ayudar a que otros descubran el proyecto. 🙏

---

## 🙏 Créditos y licencia

- **Autor:** **EA4GKQ (ÁNGEL)**
- **Coautor:** **GROK**
- **Proyectos base:** Basado en la librería `pmax` de [irekzielinski/PowerMaxAlarm](https://github.com/irekzielinski/PowerMaxAlarm) y el proyecto previo [ayasystems/PowerMaxEsp8266](https://github.com/ayasystems/PowerMaxEsp8266).
- **Licencia:** Distribuido bajo **GNU General Public License v3.0 (GPL-3.0)**. Consulta [LICENSE](LICENSE) para más detalles.

<div align="center">
  <sub>Si PowerMaxEsp8266 V2 le ha dado una segunda vida a tu alarma Visonic, ¡déjale una ⭐ al repositorio!</sub>
</div>
