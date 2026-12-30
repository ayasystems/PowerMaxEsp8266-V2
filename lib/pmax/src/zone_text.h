/*
 * PowerMaxEsp8266-V2 v2.1.3
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 *
 * Decodificador común de nombres de zona de la central (issue #1):
 * los nombres se guardan en crudo (16 bytes de la EEPROM) y se convierten a UTF-8
 * solo al emitirlos (/status, Telnet, MQTT, discovery, eventos, averías y logs).
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

// Tamaño mínimo recomendado para el buffer de salida (16 caracteres de 2 bytes + NUL)
static constexpr size_t ZONE_NAME_UTF8_SIZE = 33;

// Ajuste "Idioma de la central" (panel_lang en /config.json)
enum PanelLangSetting : uint8_t {
  PANEL_LANG_AUTO = 0,     // sueco solo si la tabla de nombres parece sueca
  PANEL_LANG_SWEDISH = 1,  // fuerza la tabla sueca
  PANEL_LANG_GENERIC = 2   // sin tabla: UTF-8 válido o Latin-1
};

void zoneTextSetSetting(uint8_t setting);
uint8_t zoneTextGetSetting();
// "auto" | "sv" | "generic" (valor desconocido -> AUTO)
uint8_t zoneTextParseSetting(const char* s);
const char* zoneTextSettingKey(uint8_t setting);

// Analiza la tabla completa de nombres descargada (incluidos los no asignados)
void zoneTextDetectSwedish(const unsigned char* table, int len);
bool zoneTextSwedishDetected();
// true si se aplica la tabla sueca con el ajuste y la detección actuales
bool zoneTextUseSwedishTable();

// Convierte un nombre crudo a UTF-8 en out (siempre terminado en NUL). Devuelve la longitud.
size_t decodeZoneName(const char* raw, char* out, size_t outSize);
