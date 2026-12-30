/*
 * PowerMaxEsp8266-V2 v2.1.3
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 *
 * Decodificador común de nombres de zona (issue #1). Ver zone_text.h.
 */

#include "zone_text.h"
#include <string.h>
#ifdef ESP8266
#include <pgmspace.h>
#else
#include <strings.h>
#define PROGMEM
#define PGM_P const char*
#define pgm_read_byte(addr) (*(const unsigned char*)(addr))
#define pgm_read_ptr(addr) (*(void* const*)(addr))
#endif

namespace {

uint8_t g_setting = PANEL_LANG_AUTO;
bool g_swedishDetected = false;

// Tabla sueca: códigos de control -> UTF-8. Para añadir un idioma, crear otra tabla igual.
struct CharMapEntry {
  uint8_t code;
  char utf8[3];
};
const CharMapEntry SWEDISH_MAP[] PROGMEM = {
  {0x01, "\xC3\x85"},  // Å (inferido por la secuencia 01/02, 03/04, 05/06)
  {0x02, "\xC3\xA5"},  // å
  {0x03, "\xC3\x96"},  // Ö
  {0x04, "\xC3\xB6"},  // ö
  {0x05, "\xC3\x84"},  // Ä (inferido)
  {0x06, "\xC3\xA4"},  // ä
};

// Palabras distintivas suecas (esqueleto ASCII) para la detección automática.
const char SW_W0[] PROGMEM = "vardagsrum";
const char SW_W1[] PROGMEM = "tvattstuga";
const char SW_W2[] PROGMEM = "sovrum";
const char SW_W3[] PROGMEM = "badrum";
const char SW_W4[] PROGMEM = "kallare";
const char SW_W5[] PROGMEM = "arbetsrum";
const char SW_W6[] PROGMEM = "forrad";
const char SW_W7[] PROGMEM = "overvaning";
const char SW_W8[] PROGMEM = "kok";
const char SW_W9[] PROGMEM = "dorr";
const char SW_W10[] PROGMEM = "entre";
const char SW_W11[] PROGMEM = "vaning";
const char* const SWEDISH_WORDS[] PROGMEM = {
  SW_W0, SW_W1, SW_W2, SW_W3, SW_W4, SW_W5, SW_W6, SW_W7, SW_W8, SW_W9, SW_W10, SW_W11
};
const int SWEDISH_WORDS_CNT = sizeof(SWEDISH_WORDS) / sizeof(SWEDISH_WORDS[0]);

const char* swedishLookup(unsigned char c) {
  for (size_t i = 0; i < sizeof(SWEDISH_MAP) / sizeof(SWEDISH_MAP[0]); i++) {
    if (pgm_read_byte(&SWEDISH_MAP[i].code) == c) return SWEDISH_MAP[i].utf8;
  }
  return nullptr;
}

// Longitud de la secuencia UTF-8 válida que empieza en p (máx avail bytes), o 0 si no es válida.
int utf8SeqLen(const unsigned char* p, size_t avail) {
  unsigned char c = p[0];
  if (c < 0x80) return (c >= 0x20 && c != 0x7F) ? 1 : 0;
  int need;
  if (c >= 0xC2 && c <= 0xDF) need = 2;
  else if (c >= 0xE0 && c <= 0xEF) need = 3;
  else if (c >= 0xF0 && c <= 0xF4) need = 4;
  else return 0;
  if ((size_t)need > avail) return 0;
  for (int i = 1; i < need; i++) {
    if ((p[i] & 0xC0) != 0x80) return 0;
  }
  if (need == 3) {
    if (c == 0xE0 && p[1] < 0xA0) return 0;
    if (c == 0xED && p[1] >= 0xA0) return 0;
  }
  if (need == 4) {
    if (c == 0xF0 && p[1] < 0x90) return 0;
    if (c == 0xF4 && p[1] >= 0x90) return 0;
  }
  return need;
}

// Longitud útil: hasta NUL, 0xFF (relleno) o 16 bytes.
size_t rawLen(const unsigned char* s) {
  size_t n = 0;
  while (n < 16 && s[n] != 0 && s[n] != 0xFF) n++;
  return n;
}

// ¿Todos los bytes altos forman UTF-8 válido? Los controles se ignoran (se tratan aparte).
bool highBytesAreUtf8(const unsigned char* s, size_t n) {
  size_t i = 0;
  while (i < n) {
    if (s[i] < 0x80) { i++; continue; }
    int len = utf8SeqLen(s + i, n - i);
    if (len == 0) return false;
    i += (size_t)len;
  }
  return true;
}

// Escribe 'len' bytes si caben completos (nunca corta un carácter multibyte).
bool put(char* out, size_t outSize, size_t& o, const char* src, size_t len) {
  if (o + len + 1 > outSize) return false;
  memcpy(out + o, src, len);
  o += len;
  return true;
}

char lowerAscii(char c) {
  return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

// Letra base ASCII de un byte alto Latin-1 o de un código sueco, o 0 si no aplica.
char baseLetter(unsigned char c) {
  switch (c) {
    case 0x01: case 0x02: case 0x05: case 0x06: return 'a';
    case 0x03: case 0x04: return 'o';
    case 0xC0: case 0xC1: case 0xC2: case 0xC3: case 0xC4: case 0xC5:
    case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE5: return 'a';
    case 0xC8: case 0xC9: case 0xCA: case 0xCB:
    case 0xE8: case 0xE9: case 0xEA: case 0xEB: return 'e';
    case 0xCC: case 0xCD: case 0xCE: case 0xCF:
    case 0xEC: case 0xED: case 0xEE: case 0xEF: return 'i';
    case 0xD2: case 0xD3: case 0xD4: case 0xD5: case 0xD6: case 0xD8:
    case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6: case 0xF8: return 'o';
    case 0xD9: case 0xDA: case 0xDB: case 0xDC:
    case 0xF9: case 0xFA: case 0xFB: case 0xFC: return 'u';
    case 0xD1: case 0xF1: return 'n';
    case 0xC7: case 0xE7: return 'c';
    default: return 0;
  }
}

}  // namespace

void zoneTextSetSetting(uint8_t setting) {
  g_setting = (setting <= PANEL_LANG_GENERIC) ? setting : (uint8_t)PANEL_LANG_AUTO;
}

uint8_t zoneTextGetSetting() { return g_setting; }

uint8_t zoneTextParseSetting(const char* s) {
  if (!s) return PANEL_LANG_AUTO;
  if (strcmp(s, "sv") == 0) return PANEL_LANG_SWEDISH;
  if (strcmp(s, "generic") == 0) return PANEL_LANG_GENERIC;
  return PANEL_LANG_AUTO;
}

const char* zoneTextSettingKey(uint8_t setting) {
  if (setting == PANEL_LANG_SWEDISH) return "sv";
  if (setting == PANEL_LANG_GENERIC) return "generic";
  return "auto";
}

bool zoneTextSwedishDetected() { return g_swedishDetected; }

bool zoneTextUseSwedishTable() {
  if (g_setting == PANEL_LANG_SWEDISH) return true;
  if (g_setting == PANEL_LANG_GENERIC) return false;
  return g_swedishDetected;
}

size_t decodeZoneName(const char* raw, char* out, size_t outSize) {
  if (!out || outSize == 0) return 0;
  out[0] = '\0';
  if (!raw) return 0;
  const unsigned char* s = (const unsigned char*)raw;
  const size_t n = rawLen(s);
  const bool utf8 = highBytesAreUtf8(s, n);
  const bool swedish = zoneTextUseSwedishTable();
  size_t o = 0;
  size_t i = 0;
  while (i < n) {
    unsigned char c = s[i];
    if (c >= 0x20 && c <= 0x7E) {
      if (!put(out, outSize, o, (const char*)&s[i], 1)) break;
      i++;
    } else if (c < 0x20) {
      const char* m = swedish ? swedishLookup(c) : nullptr;
      if (m) {
        char tmp[2] = {(char)pgm_read_byte(m), (char)pgm_read_byte(m + 1)};
        if (!put(out, outSize, o, tmp, 2)) break;
      } else {
        if (!put(out, outSize, o, "?", 1)) break;
      }
      i++;
    } else if (c == 0x7F) {
      if (!put(out, outSize, o, "?", 1)) break;
      i++;
    } else if (utf8) {
      int len = utf8SeqLen(s + i, n - i);
      if (len <= 0) {
        if (!put(out, outSize, o, "?", 1)) break;
        i++;
      } else {
        if (!put(out, outSize, o, (const char*)(s + i), (size_t)len)) break;
        i += (size_t)len;
      }
    } else if (c >= 0xA0 && c <= 0xFE) {
      // Latin-1 -> UTF-8 (cubre á é í ó ú ü ñ y mayúsculas)
      char tmp[2] = {(char)(c < 0xC0 ? 0xC2 : 0xC3), (char)(c < 0xC0 ? c : (c - 0x40))};
      if (!put(out, outSize, o, tmp, 2)) break;
      i++;
    } else {
      // 0x80-0x9F
      if (!put(out, outSize, o, "?", 1)) break;
      i++;
    }
  }
  out[o] = '\0';
  return o;
}

void zoneTextDetectSwedish(const unsigned char* table, int len) {
  g_swedishDetected = false;
  if (!table || len <= 0) return;
  int hits = 0;
  bool strong = false;
  for (int off = 0; off + 16 <= len && off < 32 * 16; off += 16) {
    const unsigned char* e = table + off;
    size_t n = rawLen(e);
    if (n == 0) continue;
    bool utf8 = highBytesAreUtf8(e, n);
    char sk[17];
    size_t k = 0;
    for (size_t i = 0; i < n && k < sizeof(sk) - 1;) {
      unsigned char c = e[i];
      if (c < 0x80) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) sk[k++] = lowerAscii((char)c);
        else if (c == ' ') sk[k++] = ' ';
        else { char b = baseLetter(c); if (b) sk[k++] = b; }
        i++;
      } else if (utf8) {
        int l = utf8SeqLen(e + i, n - i);
        if (l == 2 && e[i] == 0xC3) { char b = baseLetter(e[i + 1]); if (b) sk[k++] = b; }
        i += (l > 0) ? (size_t)l : 1;
      } else {
        char b = baseLetter(c);
        if (b) sk[k++] = b;
        i++;
      }
    }
    sk[k] = '\0';
    bool matched = false;
    bool strongHere = false;
    for (int w = 0; w < SWEDISH_WORDS_CNT; w++) {
      char word[12];
#ifdef ESP8266
      strncpy_P(word, (PGM_P)pgm_read_ptr(&SWEDISH_WORDS[w]), sizeof(word) - 1);
#else
      strncpy(word, SWEDISH_WORDS[w], sizeof(word) - 1);
#endif
      word[sizeof(word) - 1] = '\0';
      if (strstr(sk, word)) {
        matched = true;
        // "entre" y "dorr" solos son débiles; el resto son palabras claramente suecas
        if (strcmp(word, "entre") != 0 && strcmp(word, "dorr") != 0) strongHere = true;
      }
    }
    if (matched) hits++;
    if (strongHere) strong = true;
  }
  // Una palabra claramente sueca, o al menos dos entradas con palabras débiles
  g_swedishDetected = strong || hits >= 2;
}
