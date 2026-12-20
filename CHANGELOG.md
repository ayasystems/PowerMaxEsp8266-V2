# Changelog

Comparativa entre el repositorio original (`ayasystems/PowerMaxEsp8266`, commit `b2f17e1`) y la reedición **`2.1.0-pio`** (`PowerMaxEsp8266-V2`).

*Autor: EA4GKQ (ÁNGEL) · Co-autor: GROK · Fecha de adaptación: 2026-12-20*

---

## [2.1.1] - 2026-12-20
- Versión de firmware simplificada a `2.1.1` (sin sufijo `-pio`).
- Añadido pie de página con enlace al repositorio GitHub y mensaje de agradecimiento ⭐ Star en el Web UI (8 idiomas), subpáginas (`/mqttconfig`, `/log`, `/update`, `404`) y flasheador web.
- READMEs bilingües actualizados con llamada ⭐ Star.
- **Home Assistant MQTT Auto-Discovery (especificación 2025/2026)**:
  - Sustituido `object_id` (obsoleto en HA 2025.10 / eliminado en 2026.4) por `default_entity_id` con prefijo de dominio en todas las entidades.
  - Ampliados `g_jsonDoc` (`StaticJsonDocument<1536>`) y `MQTT_PACKET_BUFFER_SIZE` / `MQTT_MAX_PACKET_SIZE` (`1280 B`) con comprobación explícita de `doc.overflowed()` antes de serializar.
  - Suscripción al mensaje de nacimiento `<prefix>/status` (`online`) para republicar automáticamente el discovery y los estados al reiniciar Home Assistant.
  - Corregidos `code_arm_required` y `code_disarm_required` para reflejar si `ha_code` está configurado.
  - Añadidos `supported_features` (`arm_home`, `arm_away`), bloque `origin`, `device.sw_version` (`FW_VERSION`), `device.configuration_url` (`http://<ip>/`), nombres de entidad limpios sin duplicar `"PowerMax "` (`name: null` en el panel principal), `state_class: "measurement"` en WiFi RSSI, `device_class: "duration"` en Last Comm y `device_class` automático por tipo de sensor de zona (`motion`, `smoke`, `moisture`, `gas`, `vibration`, `window`, `door`).

---

## Arquitectura y Build
- **Migración completa a PlatformIO** (`platformio.ini`) con plataforma fijada (`espressif8266@4.2.1`, Core 3.1.2) y librerías fijadas (`ArduinoJson@^6.21.5`, `PubSubClient@^2.8`, `WiFiManager@^2.0.17`).
- **Separación modular** del código: `src/main.cpp`, `src/mqtt.cpp`, `src/fs_config.cpp`, `include/app_config.h`, `include/app_state.h` y librería local `lib/pmax/`.
- **Migración de SPIFFS a LittleFS** para `/config.json` y soporte opcional de `include/secrets.h` (con plantilla `secrets.h.example`).
- **CI/CD con GitHub Actions** (`.github/workflows/release.yml`): compila `nodemcuv2` y `d1_mini`, verifica la integridad de todos los diccionarios i18n y publica binarios + `SHA256SUMS.txt` en GitHub Releases al crear un tag `v*`.

## Estabilidad y Memoria (RAM)
- **Reducción drástica de RAM estática** (DRAM `.data` + `.rodata` + `.bss`):
  - `DEBUG()` / `DEBUG_RAW()` migrados a `PSTR()` + `vsnprintf_P()` con salida rápida cuando no hay cliente Telnet conectado.
  - Eliminados `WiFiManager` global, `WiFiManagerParameter` globales y buffers `static` permanentes en `publishTroublesIfChanged`.
  - Sustitución de `DynamicJsonDocument` y concatenaciones `String` en publicaciones MQTT/HA por `StaticJsonDocument`, buffers estáticos compartidos y claves `F()`.
  - Buffers circulares de tamaño fijo para log interno, eventos de central (24) e historial de averías (12).
- **Priorización UART y robustez de red**:
  - `serialHandler(&pm)` atendido antes de `server.handleClient()` en `loop()` (preservando intactos los tiempos PowerMax: `50 ms` / `10 s` / `>300 ms`).
  - `WiFi.setAutoReconnect(true)`, timeout TCP MQTT acotado (`1500 ms`) con backoff exponencial, timeout de inactividad en Telnet (`10 min`) y watchdog en modo relay.
- **Nuevas métricas de salud** en `/sysinfo`: `heap_frag` (%) y `max_free_block` (B).

## Web UI e Internacionalización (i18n)
- **Dashboard moderno SPA en Flash (`PROGMEM` gzip, 0 B RAM)** generado con `tools/build_webui.py`, manteniendo polling ligero cada 8 s para priorizar estabilidad.
- **Sistema i18n modular en 8 idiomas** (`web/i18n/`: `es`, `en`, `de`, `ru`, `tr`, `pl`, `it`, `pt-BR`), selección configurable en build (`--lang all` o subconjunto), validación estricta de claves y autodetección de `navigator.language` con selector persistente.
- **Etiquetas adaptadas al tipo de sensor** (`Movimiento/Reposo` para PIR, `Abierta/Cerrada` para magnéticos, `Activa/OK` para otros).
- **Pestaña Errores y Eventos** (`/events` y `/getevents`) para ver averías activas, historial capturado y log completo de la central sin Telnet.
- **Comprobación de actualizaciones en navegador** contra GitHub Releases (`PowerMaxEsp8266-V2`) con enlace directo a `/update` (0 B RAM en el ESP8266).

## Protocolo PowerMax y MQTT
- **Timings originales 100 % preservados** (`UART0 9600 8N1`, `50 ms` lectura, `10 s` init, `>300 ms` entre comandos) y JSON `/status` retrocompatible (sin enmascarar `config`).
- **Lectura automática del log de la central (`/getevents`)**: 30 s tras completar PowerLink y cada 6 horas (solo cuando la central está en reposo).
- **Nuevo topic MQTT `powermax/troubles`** (JSON retenido) publicado al cambiar cualquier avería activa o al reconectar MQTT, listo para alertas en Node-RED / Home Assistant / Telegram.
- **Home Assistant Auto-Discovery escalonado** con `MQTT_MAX_PACKET_SIZE=1024` y disponibilidad LWT (`powermax/availability`).

## OTA
- **Doble vía de actualización**: `ArduinoOTA` (PlatformIO `espota`) y **Web OTA** en `/update` (`ESP8266HTTPUpdateServer`).
