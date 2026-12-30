# Changelog

Todos los cambios relevantes de este proyecto se documentan en este archivo (orden cronológico, versión más reciente arriba). English version: [CHANGELOG_EN.md](CHANGELOG_EN.md).

Comparativa entre el repositorio original (`ayasystems/PowerMaxEsp8266`, commit `b2f17e1`) y la reedición **`2.1.0-pio`** (`PowerMaxEsp8266-V2`).

*Autor: EA4GKQ (ÁNGEL) · Co-autor: GROK · Fecha de adaptación: 2026-12-20*

---

## [2.1.3] - 2026-12-30

### Corregido
- Nombres de zona con caracteres especiales (Refs #1): algunas centrales, como la sueca del reporte, guardan letras como å, ä y ö en códigos de control (0x01-0x06). Esos bytes salían sin escapar en el JSON de `/status`, Telnet y MQTT, y Home Assistant no podía leer el estado. Ahora un decodificador común convierte el nombre crudo a UTF-8 al emitirlo en `/status`, Telnet, estado y discovery MQTT (Home Assistant y modo Domoticz), eventos, averías y logs. Los nombres siguen guardados en crudo (16 bytes), sin aumentar el almacenamiento por zona o evento.
- Tabla sueca: 0x02=å, 0x03=Ö, 0x04=ö, 0x06=ä. 0x01=Å y 0x05=Ä se incluyen por inferencia y están marcados así en el código.
- UTF-8 válido se deja igual. Si no lo es, los bytes 0xA0-0xFE se interpretan como Latin-1 (cubre á é í ó ú ü ñ y mayúsculas). Controles desconocidos, 0x7F y 0x80-0x9F pasan a `?`. 0xFF termina el nombre. Nunca se corta un carácter multibyte.
- `writeQuotedStr` y `writeJsonEscaped` escapan comillas, barras invertidas y caracteres de control (`\u00XX`), de modo que el JSON sigue siendo válido.

### Añadido
- Ajuste **Idioma de la central** en `/mqttconfig`, guardado como `panel_lang` en `/config.json`: `auto` (por defecto), `sv` (sueco) o `generic` (genérico / Latin-1). En Auto la tabla sueca solo se aplica si la tabla completa de nombres, incluidos los no asignados, contiene palabras suecas distintivas. Las configuraciones antiguas sin la clave quedan en Auto. Guardar el ajuste vuelve a publicar el discovery.
- Diagnóstico `GET /zonenames`: tabla de nombres de zona en hexadecimal y texto decodificado, con modelo, EPROM, software y el idioma activo. Solo muestra nombres de zona.
- Detección de ventanas sobre el nombre decodificado, con `fönster`, `vindue`, `vindu` y `fenster`.
- Versión de firmware actualizada a `2.1.3`.

## [2.1.2] - 2026-12-20

### Añadido
- Robustez OTA: `ArduinoOTA.onStart` detiene ahora WebServer, MQTT y Telnet (y `/update` por HTTP desconecta MQTT/Telnet) para liberar heap contiguo y evitar que la OTA se bloquee a mitad de transferencia.
- Watchdog de recuperación OTA: `ArduinoOTA.onError` llama ahora a `ESP.restart()` (en lugar de reactivar `server.begin()`, que podía dejar el puerto 80 cerrado tras un corte de red); el `loop` reinicia el ESP si una transferencia ArduinoOTA no recibe progreso durante 30 s (`OTA_STALL_TIMEOUT_MS`) o supera un límite total de 3 min (`OTA_MAX_DURATION_MS`); una subida HTTP `/update` abortada (`UPLOAD_FILE_ABORTED`) finaliza el updater y reinicia el ESP para que MQTT/Telnet/WebServer vuelvan siempre.
- Web UI: comprobación automática de GitHub Releases una vez por carga de página, cacheada 24 h en `localStorage` (`pm_upd_cache`); falla en silencio sin conexión, por timeout o por límite de peticiones.
- Web UI: punto naranja en la pestaña Sistema y banner descartable (recordado por tag de release en `pm_upd_dismissed`) con enlaces a la GitHub Release y a Web OTA (`/update`) cuando hay una versión más reciente; el cuadro de actualización de la pestaña Sistema aparece ya relleno.
- MQTT: interruptor opcional de **modo de compatibilidad con Domoticz MQTT Auto-Discovery** en `/mqttconfig` (persistido en `/config.json` como `ha_domoticz_compat`). Al activarlo publica una entidad `select` (`mode`) que Domoticz convierte en un Selector Switch `DISARM` / `ARMHOME` / `ARMAWAY`, además de `object_id` heredado y un `name` no nulo para el panel de alarma. Desactivado por defecto para mantener limpio el discovery puro de Home Assistant 2025/2026 (la configuración `select` se borra del broker al desactivarlo).
  - Detalles del modo Domoticz (basado en `MQTTAutoDiscover` de Domoticz): configuración `select` en `<prefix>/select/<client>/mode/config` con topic de estado retenido en texto plano `powermax/alarm_mode` (`DISARM` / `ARMHOME` / `ARMAWAY`, sin plantilla Jinja); los binary sensors de estado de zona, batería, tamper y Trouble usan plantillas planas (`{{ value_json.ha_active }}`, `stat_lowBattery`, `stat_tamper`, `flags_trouble`) con payload `true`/`false`; los contactos magnéticos usan siempre `device_class: door` (Domoticz solo mapea `door` y `motion`); `alarm_control_panel` mantiene el nombre "PowerMax Alarm" (Domoticz ignora este componente).
  - Nuevo campo booleano `ha_active` en `powermax/zoneN` (contacto abierto, o movimiento en los últimos 120 s) y campo entero nativo `battery` (`0` = batería baja, `90` = OK) para que Domoticz rellene directamente la columna nativa `BatteryLevel` de cada zona sin sensores `zoneN_battery` adicionales (en modo Domoticz se borran los topics de discovery retenidos heredados `zoneN_battery`).
- Diagnóstico MQTT: añadidos `heapFreePct` (% de heap libre respecto al heap tras el arranque), `heapFrag` (% de fragmentación del heap), `wifiSignalPct` (0–100 %, sin "RSSI" en la clave) y `resetReason` a `powermax/stat` y al Auto-Discovery (en modo Domoticz `wifi_signal` en % sustituye a `wifi_rssi` en dBm y borra la configuración retenida de `wifi_rssi`; en modo Home Assistant se mantiene `wifi_rssi` en dBm y se borra `wifi_signal`).
- Documentación: añadidos badge de Domoticz MQTT Auto-Discovery, entrada en la tabla de funciones, subsección dedicada y tabla de topics MQTT actualizada en `README.md` y `README.es.md`.
- Repositorio: nuevo workflow `.github/workflows/ci.yml` que compila `nodemcuv2` y `d1_mini` en cada push/PR a `main` (con badge CI en los README), historial separado en `CHANGELOG.md` (español) y `CHANGELOG_EN.md` (inglés) enlazados desde los README, y captura de Domoticz en `docs/screenshots/domoticz-switches.png`.

### Cambiado
- El botón "Buscar actualizaciones" consulta siempre GitHub en directo y refresca la caché de 24 h.
- El Auto-Discovery de HA/Domoticz no puede publicarse nunca antes de analizar la EEPROM de la central (`pm.isConfigParsed()`): el mensaje de nacimiento retenido `<prefix>/status` "online" ya no adelanta el discovery, y el discovery escalonado tiene una protección estricta.
- Etiquetas de control de alarma en español: "Armado parcial", "Armado total" y "Desarmar".
- Enlace de donación PayPal (`paypal.me/ayasystems`): `.github/FUNDING.yml` (botón Sponsor), badge y aviso en ambos README, barra superior en el Web Flasher y barra discreta bajo la cabecera del dashboard traducida a los 8 idiomas.
- Versión de firmware actualizada a `2.1.2`.

## [2.1.1] - 2026-12-20

### Añadido
- Pie de página con enlace al repositorio GitHub y mensaje de agradecimiento ⭐ Star en el Web UI (8 idiomas), subpáginas (`/mqttconfig`, `/log`, `/update`, `404`) y flasheador web.
- READMEs bilingües actualizados con llamada ⭐ Star.

### Cambiado
- Versión de firmware simplificada a `2.1.1` (sin sufijo `-pio`).
- **Home Assistant MQTT Auto-Discovery (especificación 2025/2026)**:
  - Sustituido `object_id` (obsoleto en HA 2025.10 / eliminado en 2026.4) por `default_entity_id` con prefijo de dominio en todas las entidades.
  - Ampliados `g_jsonDoc` (`StaticJsonDocument<1536>`) y `MQTT_PACKET_BUFFER_SIZE` / `MQTT_MAX_PACKET_SIZE` (`1280 B`) con comprobación explícita de `doc.overflowed()` antes de serializar.
  - Suscripción al mensaje de nacimiento `<prefix>/status` (`online`) para republicar automáticamente el discovery y los estados al reiniciar Home Assistant.
  - Corregidos `code_arm_required` y `code_disarm_required` para reflejar si `ha_code` está configurado.
  - Añadidos `supported_features` (`arm_home`, `arm_away`), bloque `origin`, `device.sw_version` (`FW_VERSION`), `device.configuration_url` (`http://<ip>/`), nombres de entidad limpios sin duplicar `"PowerMax "` (`name: null` en el panel principal), `state_class: "measurement"` en WiFi RSSI, `device_class: "duration"` en Last Comm y `device_class` automático por tipo de sensor de zona (`motion`, `smoke`, `moisture`, `gas`, `vibration`, `window`, `door`).

## [2.1.0-pio] - 2026-12-20

Reedición inicial respecto al repositorio original.

### Arquitectura y build
- **Migración completa a PlatformIO** (`platformio.ini`) con plataforma fijada (`espressif8266@4.2.1`, Core 3.1.2) y librerías fijadas (`ArduinoJson@^6.21.5`, `PubSubClient@^2.8`, `WiFiManager@^2.0.17`).
- **Separación modular** del código: `src/main.cpp`, `src/mqtt.cpp`, `src/fs_config.cpp`, `include/app_config.h`, `include/app_state.h` y librería local `lib/pmax/`.
- **Migración de SPIFFS a LittleFS** para `/config.json` y soporte opcional de `include/secrets.h` (con plantilla `secrets.h.example`).
- **CI/CD con GitHub Actions** (`.github/workflows/release.yml`): compila `nodemcuv2` y `d1_mini`, verifica la integridad de todos los diccionarios i18n y publica binarios + `SHA256SUMS.txt` en GitHub Releases al crear un tag `v*`.

### Estabilidad y memoria (RAM)
- **Reducción drástica de RAM estática** (DRAM `.data` + `.rodata` + `.bss`):
  - `DEBUG()` / `DEBUG_RAW()` migrados a `PSTR()` + `vsnprintf_P()` con salida rápida cuando no hay cliente Telnet conectado.
  - Eliminados `WiFiManager` global, `WiFiManagerParameter` globales y buffers `static` permanentes en `publishTroublesIfChanged`.
  - Sustitución de `DynamicJsonDocument` y concatenaciones `String` en publicaciones MQTT/HA por `StaticJsonDocument`, buffers estáticos compartidos y claves `F()`.
  - Buffers circulares de tamaño fijo para log interno, eventos de central (24) e historial de averías (12).
- **Priorización UART y robustez de red**:
  - `serialHandler(&pm)` atendido antes de `server.handleClient()` en `loop()` (preservando intactos los tiempos PowerMax: `50 ms` / `10 s` / `>300 ms`).
  - `WiFi.setAutoReconnect(true)`, timeout TCP MQTT acotado (`1500 ms`) con backoff exponencial, timeout de inactividad en Telnet (`10 min`) y watchdog en modo relay.
- **Nuevas métricas de salud** en `/sysinfo`: `heap_frag` (%) y `max_free_block` (B).

### Web UI e internacionalización (i18n)
- **Dashboard SPA moderno en Flash (`PROGMEM` gzip, 0 B RAM)** generado con `tools/build_webui.py`, manteniendo polling ligero cada 8 s para priorizar estabilidad.
- **Sistema i18n modular en 8 idiomas** (`web/i18n/`: `es`, `en`, `de`, `ru`, `tr`, `pl`, `it`, `pt-BR`), selección configurable en build (`--lang all` o subconjunto), validación estricta de claves y autodetección de `navigator.language` con selector persistente.
- **Etiquetas adaptadas al tipo de sensor** (`Movimiento/Reposo` para PIR, `Abierta/Cerrada` para magnéticos, `Activa/OK` para otros).
- **Pestaña Errores y Eventos** (`/events` y `/getevents`) para ver averías activas, historial capturado y log completo de la central sin Telnet.
- **Comprobación de actualizaciones en el navegador** contra GitHub Releases (`PowerMaxEsp8266-V2`) con enlace directo a `/update` (0 B RAM en el ESP8266).

### Protocolo PowerMax y MQTT
- **Tiempos originales 100 % preservados** (`UART0 9600 8N1`, `50 ms` lectura, `10 s` init, `>300 ms` entre comandos) y JSON `/status` retrocompatible (sin enmascarar `config`).
- **Lectura automática del log de la central (`/getevents`)**: 30 s tras completar PowerLink y cada 6 horas (solo cuando la central está en reposo).
- **Nuevo topic MQTT `powermax/troubles`** (JSON retenido) publicado al cambiar cualquier avería activa o al reconectar MQTT, listo para alertas en Node-RED / Home Assistant / Telegram.
- **Home Assistant Auto-Discovery escalonado** con `MQTT_MAX_PACKET_SIZE=1024` y disponibilidad LWT (`powermax/availability`).

### OTA
- **Doble vía de actualización**: `ArduinoOTA` (PlatformIO `espota`) y **Web OTA** en `/update` (`ESP8266HTTPUpdateServer`).
