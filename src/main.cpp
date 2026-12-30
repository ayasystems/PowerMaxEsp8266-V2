/*
 * PowerMaxEsp8266 (PlatformIO v2.1.1)
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 * Rebuild & adaptation date: 2026-12-20
 */

#include <Arduino.h>
#include <LittleFS.h>
#include <DNSServer.h>
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <ESP8266WebServer.h>
#include <Updater.h>
#include <StreamString.h>
#include <ArduinoOTA.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <stdarg.h>
#include <pmax.h>

#include "app_config.h"
#include "app_state.h"
#include "web_ui.h"
#include "web_subpages.h"

// Global instances
MyPowerMax pm;
ESP8266WebServer server(80);
WiFiClient wifiClientMQTT;
PubSubClient clientMqtt(wifiClientMQTT);
char g_jsonOutBuf[MQTT_PACKET_BUFFER_SIZE];
StaticJsonDocument<1536> g_jsonDoc;
static char g_dbgBuf[256];

#ifdef PM_ENABLE_LAN_BROADCAST
IPAddress PM_LAN_BROADCAST_IP(224, 192, 32, 12);
WiFiUDP udp;
unsigned int packetCnt = 0;
#endif

#ifdef PM_ENABLE_OTA_UPDATES
static bool otaInProgress = false;
static unsigned long otaStartMs = 0;
static unsigned long otaLastActivityMs = 0;
static constexpr unsigned long OTA_STALL_TIMEOUT_MS = 30000UL;   // 30 s without any progress
static constexpr unsigned long OTA_MAX_DURATION_MS = 180000UL;   // 3 min absolute cap
#endif

#ifdef PM_ENABLE_TELNET_ACCESS
WiFiServer telnetServer(23);
WiFiClient telnetClient;
static unsigned long telnetLastActivityMs = 0;
#endif

// Configuration state
char mqtt_server[40] = "none";
char mqtt_port[6] = "1883";
char mqtt_user[40] = "";
char mqtt_pass[40] = "";
char mqtt_client[40] = "";
bool mqtt_retain = true;
char ha_code[10] = "";
char ha_discovery_prefix[33] = HA_DISCOVERY_PREFIX;
bool ha_domoticz_compat = false;
uint8_t panel_lang = PANEL_LANG_AUTO;  // v2.1.3: "Idioma de la central", por defecto Auto

// Trim spaces and '/' at both ends; reject MQTT wildcards (fallback to default).
void sanitizeHaPrefix(char* p) {
  size_t n = strlen(p);
  while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == '/' || p[n - 1] == '\t' || p[n - 1] == '\r' || p[n - 1] == '\n')) p[--n] = '\0';
  size_t s = 0;
  while (s < n && (p[s] == ' ' || p[s] == '/' || p[s] == '\t')) s++;
  if (s) memmove(p, p + s, n - s + 1);
  if (strchr(p, '#') || strchr(p, '+')) strlcpy(p, HA_DISCOVERY_PREFIX, 33);
}
bool shouldSaveConfig = false;

// Runtime state
unsigned long prevMqtt = 0;
unsigned long intervalMqtt = 60000;
int doReboot = 0;
byte mac[6];

unsigned long mqttLastReconnectAttempt = 0;
unsigned long mqttReconnectInterval = MQTT_RECONNECT_INITIAL_INTERVAL;

unsigned long wifiLastCheck = 0;
unsigned long wifiLostSince = 0;
unsigned long lastHeapCheck = 0;
uint32_t heapBoot = 0;
unsigned long lastNtpSync = 0;

unsigned long lastHADiscovery = 0;
bool haDiscoveryPublished = false;
bool pmConfigWasReady = false;

volatile bool deferredPublishStatFlags = false;
volatile unsigned char deferredPublishSingleZone = 0;
volatile bool deferredPublishAllZones = false;

int staggeredZoneIndex = 0;
bool staggeredZoneActive = false;

int haDiscoveryStep = 0;
bool haDiscoveryInProgress = false;

unsigned long lastSerialCommOk = 0;
bool serialCommWarned = false;

int telnetDbgLevel = LOG_NO_FILTER;

// Fixed-size RAM ring buffers for internal log, panel event log, and trouble history
int logcount = -1;
struct LogStruct {
  unsigned long timeStamp;
  char formatedTime[20];
  char Message[96];
} Logging[21];

static PanelEventEntry panelEventLog[PANEL_EVENT_LOG_MAX];
static size_t panelEventWriteIdx = 0;
static size_t panelEventCount = 0;
static unsigned long lastEventLogFetchMs = 0;
// v2.1.0 auto event-log scheduler & troubles publisher state
static unsigned long configReadySinceMs = 0;
static unsigned long lastEventLogRequestMs = 0;
static unsigned long autoEventLogNextDelayMs = AUTO_EVENTLOG_FIRST_DELAY_MS;
static uint32_t lastTroublesHash = 0;
static bool troublesPublishedValid = false;

static TroubleEventEntry troubleHistory[TROUBLE_HISTORY_MAX];
static size_t troubleWriteIdx = 0;
static size_t troubleCount = 0;

// Forward declarations
static void setPanelTime();
static boolean loopMQTT();

// ============================================================================
// Native SNTP time helpers (Europe/Madrid CET/CEST)
// ============================================================================

bool isTimeSynced() {
  return time(nullptr) > 1000000000L;
}

String getFormattedLocalTime(const char* pattern) {
  time_t nowSec = time(nullptr);
  struct tm timeinfo;
  localtime_r(&nowSec, &timeinfo);
  char buffer[32];
  strftime(buffer, sizeof(buffer), pattern, &timeinfo);
  return String(buffer);
}

static void getFormattedLocalTimeBuf(char* out, size_t outSize, const char* pattern = "%d/%m/%y %H:%M:%S") {
  time_t nowSec = time(nullptr);
  struct tm timeinfo;
  localtime_r(&nowSec, &timeinfo);
  strftime(out, outSize, pattern, &timeinfo);
}

// ============================================================================
// Logging & Ring Buffers (fixed char buffers, zero String fragmentation)
// ============================================================================

void addLog(const char* line) {
  logcount++;
  if (logcount > 20) logcount = 0;

  getFormattedLocalTimeBuf(Logging[logcount].formatedTime, sizeof(Logging[logcount].formatedTime));
  Logging[logcount].timeStamp = millis();
  strlcpy(Logging[logcount].Message, line ? line : "", sizeof(Logging[logcount].Message));
}

static inline void copyPstr(char* dst, PGM_P src, size_t dstSize) {
  if (!dst || dstSize == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  strncpy_P(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

void addLog(const __FlashStringHelper* line) {
  logcount++;
  if (logcount > 20) logcount = 0;

  getFormattedLocalTimeBuf(Logging[logcount].formatedTime, sizeof(Logging[logcount].formatedTime));
  Logging[logcount].timeStamp = millis();
  copyPstr(Logging[logcount].Message, reinterpret_cast<PGM_P>(line), sizeof(Logging[logcount].Message));
}

void addLog(const String& string) {
  addLog(string.c_str());
}

void addLog(byte loglevel, const char* line) {
  (void)loglevel;
  addLog(line);
}

void addLog(byte loglevel, const String& string) {
  addLog(loglevel, string.c_str());
}

static bool isTroubleZoneEvent(ZoneEvent ev) {
  switch (ev) {
    case ZE_TamperAlarm:
    case ZE_PanicAlarm:
    case ZE_RFJamming:
    case ZE_TamperOpen:
    case ZE_CommunicationFailure:
    case ZE_LineFailure:
    case ZE_Fuse:
    case ZE_NotActive:
    case ZE_LowBattery:
    case ZE_ACFailure:
    case ZE_FireAlarm:
    case ZE_Emergency:
    case ZE_SirenTamper:
    case ZE_SirenLowBattery:
    case ZE_SirenACFail:
      return true;
    default:
      return false;
  }
}

static void recordTroubleEvent(uint8_t zoneId, const char* zoneName, ZoneEvent ev, const char* eventStr) {
  TroubleEventEntry& e = troubleHistory[troubleWriteIdx];
  getFormattedLocalTimeBuf(e.timeStr, sizeof(e.timeStr));
  e.zoneId = zoneId;
  strlcpy(e.zoneName, (zoneName && zoneName[0]) ? zoneName : "System", sizeof(e.zoneName));
  e.eventCode = (uint8_t)ev;
  strlcpy(e.eventStr, eventStr ? eventStr : "Trouble", sizeof(e.eventStr));

  troubleWriteIdx = (troubleWriteIdx + 1) % TROUBLE_HISTORY_MAX;
  if (troubleCount < TROUBLE_HISTORY_MAX) troubleCount++;
}

static void recordPanelEvent(uint8_t num, uint8_t total,
                             uint8_t day, uint8_t month, uint16_t year,
                             uint8_t hour, uint8_t minute, uint8_t second,
                             const char* source, const char* eventStr) {
  lastEventLogFetchMs = millis();
  // PowerMax streams events from num=1 (newest) up to num=total (oldest).
  // Reset on num==1 and retain only the 24 most recent events (1..PANEL_EVENT_LOG_MAX).
  if (num == 1) {
    panelEventCount = 0;
    panelEventWriteIdx = 0;
  }
  if (num < 1 || num > PANEL_EVENT_LOG_MAX) return;

  size_t idx = (size_t)(num - 1);
  PanelEventEntry& e = panelEventLog[idx];
  e.num = num;
  e.total = total;
  snprintf_P(e.timeStr, sizeof(e.timeStr), PSTR("%02u/%02u/%04u %02u:%02u:%02u"),
             (unsigned)day, (unsigned)month, (unsigned)year,
             (unsigned)hour, (unsigned)minute, (unsigned)second);
  strlcpy(e.source, (source && source[0]) ? source : "System", sizeof(e.source));
  strlcpy(e.eventStr, (eventStr && eventStr[0]) ? eventStr : "Unknown", sizeof(e.eventStr));

  if ((size_t)num > panelEventCount) panelEventCount = (size_t)num;
}

void saveConfigCallback() {
  addLog(F("Should save config"));
  shouldSaveConfig = true;
}

void LOG(const char* format, ...) {
#ifdef PM_ENABLE_TELNET_ACCESS
  if (!telnetClient.connected()) return;
  va_list ap;
  va_start(ap, format);
  int n = vsnprintf(g_dbgBuf, sizeof(g_dbgBuf), format, ap);
  va_end(ap);
  if (n > 0) {
    size_t len = (size_t)n < sizeof(g_dbgBuf) ? (size_t)n : sizeof(g_dbgBuf) - 1;
    telnetClient.write((const uint8_t*)g_dbgBuf, len);
  }
#else
  (void)format;
#endif
}

// ============================================================================
// MyPowerMax callbacks
// ============================================================================

static bool isTroubleLogEvent(unsigned char code) {
  switch (code) {
    case 10: case 11: case 12: case 13: case 14: case 15:
    case 32: case 35: case 38: case 39: case 41: case 43:
    case 45: case 47: case 49: case 51: case 54: case 56:
    case 59: case 60: case 62: case 65: case 66: case 67:
    case 69: case 71: case 73: case 75: case 77: case 79:
    case 86: case 93: case 98:
    case 101: case 103: case 105: case 107: case 109:
    case 111: case 113: case 115: case 117: case 121:
    case 123: case 125: case 131: case 132: case 134:
    case 136: case 138: case 139: case 141: case 145:
    case 147: case 149: case 150: case 151:
      return true;
    default:
      return false;
  }
}

void MyPowerMax::OnStatusChange(const PlinkBuffer* Buff) {
  PowerMaxAlarm::OnStatusChange(Buff);

  const unsigned char srcCode = Buff->buffer[3];
  const unsigned char evCode = Buff->buffer[4];
  const char* srcStr = (srcCode >= 1 && srcCode < MAX_ZONE_COUNT && PowerMaxAlarm::zone[srcCode].enrolled)
                         ? this->getZoneName(srcCode)
                         : this->GetStrPmaxEventSource(srcCode);
  char srcUtf8[ZONE_NAME_UTF8_SIZE];  // v2.1.3: copia decodificada solo para el log
  decodeZoneName(srcStr, srcUtf8, sizeof(srcUtf8));
  const char* evStr = this->GetStrPmaxLogEvents(evCode);

  switch (evCode) {
    case 0x51:
      addLog(F("Event Alarm: Arm Home"));
      break;
    case 0x53:
      addLog(F("Event Alarm: Quick Arm Home"));
      break;
    case 0x52:
      addLog(F("Event Alarm: Arm Away"));
      break;
    case 0x54:
      addLog(F("Event Alarm: Quick Arm Away"));
      break;
    case 0x55:
      addLog(F("Event Alarm: Disarm"));
      break;
    default:
      // v2.1.3: log con el nombre decodificado
      // addLog("Event (" + String(srcStr) + "): " + String(evStr));
      addLog("Event (" + String(srcUtf8) + "): " + String(evStr));
      break;
  }

  // Record panel/sensor trouble & security events from 0xA7 (codes 1..9 are recorded in OnAlarmStarted)
  if (isTroubleLogEvent(evCode)) {
    recordTroubleEvent(srcCode, srcStr, ZE_None, evStr);
  }

  publishAlarmFlags();
  publishAlarmStat();
}

void MyPowerMax::OnSytemArmed(unsigned char armType, const char* armTypeStr, unsigned char whoArmed, const char* whoArmedStr) {
  addLog("Armed by : " + String(whoArmedStr));
  publishSytemArmed(whoArmed, whoArmedStr, armType, armTypeStr);
}

void MyPowerMax::OnSytemDisarmed(unsigned char whoDisarmed, const char* whoDisarmedStr) {
  addLog("Disarmed by : " + String(whoDisarmedStr));
  publishSytemDisarmed(whoDisarmed, whoDisarmedStr);
}

void MyPowerMax::OnAlarmStarted(unsigned char alarmType, const char* alarmTypeStr, unsigned char zoneTripped, const char* zoneTrippedStr) {
  addLog("System ALARM raised by : " + String(zoneTrippedStr));
  recordTroubleEvent(zoneTripped, zoneTrippedStr, ZE_PanicAlarm, alarmTypeStr);
  publishAlarmStarted(alarmType, alarmTypeStr, zoneTripped, zoneTrippedStr);
}

void MyPowerMax::OnAlarmCancelled(unsigned char whoDisarmed, const char* whoDisarmedStr) {
  addLog("Alarm called by : " + String(whoDisarmedStr));
  publishAlarmCancelled(whoDisarmed, whoDisarmedStr);
}

void MyPowerMax::OnStatusUpdatePanel(const PlinkBuffer* Buff) {
  SystemStatus prevStat = PowerMaxAlarm::stat;
  unsigned char prevFlags = PowerMaxAlarm::flags;

  PowerMaxAlarm::OnStatusUpdatePanel(Buff);

  if (PowerMaxAlarm::stat != prevStat || PowerMaxAlarm::flags != prevFlags) {
    if (PowerMaxAlarm::stat != prevStat) {
      addLog("Panel status changed: " + String(GetStrPmaxSystemStatus(PowerMaxAlarm::stat)));
    }
    deferredPublishStatFlags = true;
  }

  if (this->isZoneEvent()) {
    const unsigned char zoneId = Buff->buffer[5];
    ZoneEvent eventType = (ZoneEvent)Buff->buffer[6];
    const char* zName = (zoneId > 0 && zoneId < MAX_ZONE_COUNT) ? this->getZoneName(zoneId) : "System";
    char zNameUtf8[ZONE_NAME_UTF8_SIZE];  // v2.1.3: copia decodificada solo para el log
    decodeZoneName(zName, zNameUtf8, sizeof(zNameUtf8));
    const char* evStr = this->GetStrPmaxZoneEventTypes(eventType);

    if (zoneId < MAX_ZONE_COUNT) {
      if (eventType == ZE_Violated) {
        PowerMaxAlarm::zone[zoneId].stat.doorOpen = true;
      } else if (eventType == ZE_NotActive) {
        PowerMaxAlarm::zone[zoneId].stat.doorOpen = false;
      }
    }

    if (isTroubleZoneEvent(eventType)) {
      recordTroubleEvent(zoneId, zName, eventType, evStr);
    }

    // v2.1.3: log con el nombre decodificado; el historial de averías guarda el nombre crudo
    // addLog("Zone " + String(zoneId) + " (" + String(zName) + "): " + String(evStr));
    addLog("Zone " + String(zoneId) + " (" + String(zNameUtf8) + "): " + String(evStr));
    if (zoneId > 0 && zoneId < MAX_ZONE_COUNT) {
      deferredPublishSingleZone = zoneId;
    }
  }
}

void MyPowerMax::OnStatusUpdateZoneBat(const PlinkBuffer* Buff) {
  PowerMaxAlarm::OnStatusUpdateZoneBat(Buff);

  for (int i = 1; i < MAX_ZONE_COUNT; i++) {
    if (PowerMaxAlarm::zone[i].enrolled && PowerMaxAlarm::zone[i].lastEvent == ZE_None) {
      PowerMaxAlarm::zone[i].lastEvent = PowerMaxAlarm::zone[i].stat.doorOpen ? ZE_Open : ZE_Closed;
    }
  }

  deferredPublishAllZones = true;
}

void MyPowerMax::OnStatusUpdateZoneTamper(const PlinkBuffer* Buff) {
  PowerMaxAlarm::OnStatusUpdateZoneTamper(Buff);
  deferredPublishAllZones = true;
}

void MyPowerMax::OnStatusUpdateZoneBypassed(const PlinkBuffer* Buff) {
  PowerMaxAlarm::OnStatusUpdateZoneBypassed(Buff);
  deferredPublishAllZones = true;
}

void MyPowerMax::OnEventLog(const PlinkBuffer* Buff) {
  PowerMaxAlarm::OnEventLog(Buff);

  const uint8_t total = Buff->buffer[1];
  const uint8_t num = Buff->buffer[2];
  const uint8_t sec = Buff->buffer[3];
  const uint8_t min = Buff->buffer[4];
  const uint8_t hour = Buff->buffer[5];
  const uint8_t day = Buff->buffer[6];
  const uint8_t month = Buff->buffer[7];
  const uint16_t year = (uint16_t)(2000 + Buff->buffer[8]);
  const unsigned char zoneId = Buff->buffer[9];
  const char* src = (zoneId >= 1 && zoneId < MAX_ZONE_COUNT && PowerMaxAlarm::zone[zoneId].enrolled)
                      ? this->getZoneName(zoneId)
                      : this->GetStrPmaxEventSource(zoneId);
  const char* evStr = this->GetStrPmaxLogEvents(Buff->buffer[10]);

  recordPanelEvent(num, total, day, month, year, hour, min, sec, src, evStr);
}

void MyPowerMax::OnPanelDateTime(unsigned char year, unsigned char month, unsigned char day,
                                 unsigned char hour, unsigned char minutes, unsigned char seconds) {
  char buf[72];
  snprintf_P(buf, sizeof(buf), PSTR("Panel clock read: %02u/%02u/20%02u %02u:%02u:%02u"),
             (unsigned)day, (unsigned)month, (unsigned)year,
             (unsigned)hour, (unsigned)minutes, (unsigned)seconds);
  addLog(buf);
}

// ============================================================================
// JSON streaming helpers (low-RAM for ESP8266)
// ============================================================================

static void writeJsonEscaped(Print& c, const char* s) {
  c.write('"');
  if (s) {
    while (*s) {
      char ch = *s++;
      if (ch == '"' || ch == '\\') {
        c.write('\\');
        c.write(ch);
      } else if ((unsigned char)ch >= 0x20) {
        c.write(ch);
      } else {
        // v2.1.3: los controles restantes se escapan como \u00XX en vez de perderse
        char esc[7];
        snprintf_P(esc, sizeof(esc), PSTR("\\u%04X"), (unsigned)(unsigned char)ch);
        c.print(esc);
      }
    }
  }
  c.write('"');
}

// ============================================================================
// Web handlers (plain HTTP GET endpoints preserved for LAN compatibility)
// ============================================================================

static void sendRedirectRoot() {
  server.sendHeader("Connection", "close");
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

static void handlewm() {
  startOnDemandConfigPortal();
  sendRedirectRoot();
}

static void handleDisarm() {
  pm.sendCommand(Pmax_DISARM);
  sendRedirectRoot();
}

static void handleTime() {
  sendRedirectRoot();
  setPanelTime();
}

static void handleArmaway() {
  pm.sendCommand(Pmax_ARMAWAY);
  sendRedirectRoot();
}

static void handleArmHome() {
  pm.sendCommand(Pmax_ARMHOME);
  sendRedirectRoot();
}

static void handleRoot() {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("Connection", "close");
  server.send_P(200, "text/html", reinterpret_cast<const char*>(WEB_UI_HTML_GZ), WEB_UI_HTML_GZ_LEN);
}

static void handleSysInfo() {
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  char timeBuf[24];
  getFormattedLocalTimeBuf(timeBuf, sizeof(timeBuf));
  String ipStr = WiFi.localIP().toString();
  String ssidStr = WiFi.SSID();
  String coreStr = ESP.getCoreVersion();
  String resetStr = ESP.getResetReason();

  doc[F("fw_version")] = FW_VERSION;
  doc[F("uptime")] = os_getCurrentTimeSec();
  doc[F("local_time")] = timeBuf;
  doc[F("free_heap")] = ESP.getFreeHeap();
  doc[F("heap_frag")] = ESP.getHeapFragmentation();
  doc[F("max_free_block")] = ESP.getMaxFreeBlockSize();
  doc[F("rssi")] = WiFi.RSSI();
  doc[F("wifi_ssid")] = ssidStr;
  doc[F("ip")] = ipStr;
  doc[F("mqtt_connected")] = isMqttConnected();
  doc[F("mqtt_server")] = mqtt_server;
  doc[F("mqtt_port")] = mqtt_port;
  doc[F("mqtt_user")] = mqtt_user;
  doc[F("mqtt_client")] = mqtt_client;
  doc[F("mqtt_retain")] = mqtt_retain;
  doc[F("ha_discovery_prefix")] = ha_discovery_prefix;
  doc[F("ha_domoticz_compat")] = ha_domoticz_compat;
  doc[F("panel_lang")] = zoneTextSettingKey(panel_lang);  // v2.1.3
  doc[F("panel_lang_swedish_detected")] = zoneTextSwedishDetected();
  doc[F("panel_lang_active")] = zoneTextUseSwedishTable() ? "sv" : "generic";
  doc[F("esp_core")] = coreStr;
  doc[F("esp_sdk")] = ESP.getSdkVersion();
  doc[F("mqtt_max_packet_size")] = (int)clientMqtt.getBufferSize();
  doc[F("reset_reason")] = resetStr;
  doc[F("enrolled_zones")] = (int)pm.getEnrolledZoneCnt();

  serializeJson(doc, g_jsonOutBuf, sizeof(g_jsonOutBuf));
  server.sendHeader(F("Cache-Control"), F("no-cache"));
  server.sendHeader(F("Connection"), F("close"));
  server.send(200, F("application/json"), g_jsonOutBuf);
}

// Enumerates active troubles (panel flags + tripped zones + per-zone state).
// Shared by /events and the MQTT powermax/troubles publisher.
template <typename F>
static void forEachActiveTrouble(F emitTrouble) {
  bool troubleFlag = pm.isFlagSet(2);
  bool alertMem = pm.isFlagSet(1);
  bool alarmEv = pm.isFlagSet(7);
  char title[48];
  char detail[112];

  if (alarmEv || pm.getAlarmState() > 0) {
    copyPstr(title, PSTR("Alarma activa en central"), sizeof(title));
    emitTrouble("ALARM", "error", title, pm.GetStrPmaxLogEvents(pm.getAlarmState()));
  }
  if (troubleFlag) {
    copyPstr(title, PSTR("Flag de avería activo en la central"), sizeof(title));
    copyPstr(detail, PSTR("Comprueba el log de eventos de la central (AC, línea telefónica, batería panel o supervisión RF)."), sizeof(detail));
    emitTrouble("TROUBLE", "warning", title, detail);
  }
  if (alertMem) {
    copyPstr(title, PSTR("Alerta en memoria de la central"), sizeof(title));
    copyPstr(detail, PSTR("Hay un evento de alarma anterior pendiente de revisar o borrar en el panel."), sizeof(detail));
    emitTrouble("ALERT_MEM", "warning", title, detail);
  }

  // Tripped zones
  for (int i = 0; i < MAX_ZONE_COUNT; i++) {
    int zid = pm.getAlarmTrippedZones(i);
    if (zid <= 0) break;
    copyPstr(title, PSTR("Zona disparada"), sizeof(title));
    // v2.1.3: nombre de zona decodificado en el detalle de averías
    // snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s) disparada durante la última alarma"), zid, pm.getZoneName((unsigned char)zid));
    char znUtf8[ZONE_NAME_UTF8_SIZE];
    decodeZoneName(pm.getZoneName((unsigned char)zid), znUtf8, sizeof(znUtf8));
    snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s) disparada durante la última alarma"), zid, znUtf8);
    emitTrouble("TRIPPED", "error", title, detail);
  }

  // Per-zone low battery / tamper / bypass
  for (int ix = 1; ix < MAX_ZONE_COUNT; ix++) {
    const Zone& z = pm.getAlarmZone(ix);
    if (!z.enrolled) continue;
    if (z.stat.lowBattery) {
      copyPstr(title, PSTR("Batería baja en sensor"), sizeof(title));
      // v2.1.3: nombre de zona decodificado
      // snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s)"), ix, z.name);
      char znUtf8[ZONE_NAME_UTF8_SIZE];
      decodeZoneName(z.name, znUtf8, sizeof(znUtf8));
      snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s)"), ix, znUtf8);
      emitTrouble("LOW_BAT", "warning", title, detail);
    }
    if (z.stat.tamper) {
      copyPstr(title, PSTR("Sabotaje (Tamper) en sensor"), sizeof(title));
      // v2.1.3: nombre de zona decodificado
      // snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s)"), ix, z.name);
      char znUtf8[ZONE_NAME_UTF8_SIZE];
      decodeZoneName(z.name, znUtf8, sizeof(znUtf8));
      snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s)"), ix, znUtf8);
      emitTrouble("TAMPER", "error", title, detail);
    }
    if (z.stat.bypased) {
      copyPstr(title, PSTR("Zona en bypass"), sizeof(title));
      // v2.1.3: nombre de zona decodificado
      // snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s)"), ix, z.name);
      char znUtf8[ZONE_NAME_UTF8_SIZE];
      decodeZoneName(z.name, znUtf8, sizeof(znUtf8));
      snprintf_P(detail, sizeof(detail), PSTR("Zona %d (%s)"), ix, znUtf8);
      emitTrouble("BYPASS", "warning", title, detail);
    }
  }
}

static void handleEvents() {
  WiFiClient client = server.client();
  client.print(F("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-cache\r\nConnection: close\r\n\r\n"));

  bool troubleFlag = pm.isFlagSet(2);
  bool alertMem = pm.isFlagSet(1);
  bool bypassOn = pm.isFlagSet(3);

  client.print(F("{\"flags_trouble\":"));
  client.print(troubleFlag ? F("true") : F("false"));
  client.print(F(",\"flags_alertInMemory\":"));
  client.print(alertMem ? F("true") : F("false"));
  client.print(F(",\"flags_bypasOn\":"));
  client.print(bypassOn ? F("true") : F("false"));

  // Active troubles derived live from panel flags + zones
  client.print(F(",\"active_troubles\":["));
  bool first = true;
  auto emitTrouble = [&](const char* code, const char* severity, const char* title, const char* detail) {
    if (!first) client.write(',');
    first = false;
    client.print(F("{\"code\":"));
    writeJsonEscaped(client, code);
    client.print(F(",\"severity\":"));
    writeJsonEscaped(client, severity);
    client.print(F(",\"title\":"));
    writeJsonEscaped(client, title);
    client.print(F(",\"detail\":"));
    writeJsonEscaped(client, detail);
    client.write('}');
  };

  forEachActiveTrouble(emitTrouble);
  client.write(']');

  // Captured granular trouble history (newest first)
  client.print(F(",\"trouble_history\":["));
  for (size_t i = 0; i < troubleCount; i++) {
    size_t idx = (troubleWriteIdx + TROUBLE_HISTORY_MAX - 1 - i) % TROUBLE_HISTORY_MAX;
    const TroubleEventEntry& e = troubleHistory[idx];
    if (i > 0) client.write(',');
    client.print(F("{\"time\":"));
    writeJsonEscaped(client, e.timeStr);
    client.print(F(",\"zone_id\":"));
    client.print(e.zoneId);
    client.print(F(",\"zone\":"));
    // v2.1.3: el historial guarda el nombre crudo; se decodifica al emitir
    // writeJsonEscaped(client, e.zoneName);
    char histUtf8[ZONE_NAME_UTF8_SIZE];
    decodeZoneName(e.zoneName, histUtf8, sizeof(histUtf8));
    writeJsonEscaped(client, histUtf8);
    client.print(F(",\"event\":"));
    writeJsonEscaped(client, e.eventStr);
    client.write('}');
  }
  client.write(']');

  // Panel Event Log entries from OnEventLog() (num=1 newest first, up to PANEL_EVENT_LOG_MAX)
  client.print(F(",\"event_log\":["));
  for (size_t i = 0; i < panelEventCount; i++) {
    const PanelEventEntry& e = panelEventLog[i];
    if (i > 0) client.write(',');
    client.print(F("{\"num\":"));
    client.print(e.num);
    client.print(F(",\"total\":"));
    client.print(e.total);
    client.print(F(",\"time\":"));
    writeJsonEscaped(client, e.timeStr);
    client.print(F(",\"source\":"));
    // v2.1.3: el registro de eventos guarda el nombre crudo; se decodifica al emitir
    // writeJsonEscaped(client, e.source);
    char srcUtf8[ZONE_NAME_UTF8_SIZE];
    decodeZoneName(e.source, srcUtf8, sizeof(srcUtf8));
    writeJsonEscaped(client, srcUtf8);
    client.print(F(",\"event\":"));
    writeJsonEscaped(client, e.eventStr);
    client.write('}');
  }
  client.print(F("],\"event_log_count\":"));
  client.print(panelEventCount);
  client.print(F(",\"last_fetch_age_s\":"));
  if (lastEventLogFetchMs == 0) {
    client.print(-1);
  } else {
    client.print((millis() - lastEventLogFetchMs) / 1000UL);
  }
  client.write('}');
  client.stop();
}

static void handleGetEvents() {
  panelEventWriteIdx = 0;
  panelEventCount = 0;
  addLog(F("Requested panel event log (Pmax_GETEVENTLOG)"));
  pm.sendCommand(Pmax_GETEVENTLOG);
  lastEventLogRequestMs = millis();
  autoEventLogNextDelayMs = AUTO_EVENTLOG_INTERVAL_MS;

  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("Connection", "close");
  server.send(200, "application/json", "{\"ok\":true}");
}

// ============================================================================
// Unified V2 subpage streaming helpers (PROGMEM + chunked HTTP, 0 B RAM growth)
// ============================================================================

enum V2SubpageTab : uint8_t {
  V2_TAB_NONE = 0,
  V2_TAB_MQTT,
  V2_TAB_LOG,
  V2_TAB_OTA
};

static void sendHtmlEscaped(const char* s) {
  if (!s || !*s) return;
  char buf[64];
  size_t n = 0;
  auto flush = [&]() {
    if (n) {
      server.sendContent(buf, n);
      n = 0;
    }
  };
  while (*s) {
    const char* rep = nullptr;
    char c = *s++;
    switch (c) {
      case '&':  rep = "&amp;";  break;
      case '<':  rep = "&lt;";   break;
      case '>':  rep = "&gt;";   break;
      case '"':  rep = "&quot;"; break;
      case '\'': rep = "&#39;";  break;
      default: break;
    }
    if (rep) {
      size_t rlen = strlen(rep);
      if (n + rlen >= sizeof(buf)) flush();
      memcpy(buf + n, rep, rlen);
      n += rlen;
    } else {
      if (n + 1 >= sizeof(buf)) flush();
      buf[n++] = c;
    }
  }
  flush();
}

static void sendV2SubpageStart(V2SubpageTab active,
                               const __FlashStringHelper* titleEn,
                               const __FlashStringHelper* subEn,
                               const __FlashStringHelper* subEs,
                               int httpCode = 200) {
  server.sendHeader(F("Cache-Control"), F("no-cache"));
  server.sendHeader(F("Connection"), F("close"));
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(httpCode, F("text/html; charset=utf-8"), F(""));

  server.sendContent_P(V2_HEAD_A);
  server.sendContent(titleEn);
  server.sendContent_P(V2_HEAD_B);
  server.sendContent(F("data-es=\""));
  server.sendContent(subEs);
  server.sendContent(F("\">"));
  server.sendContent(subEn);
  server.sendContent_P(V2_HEAD_C);

  if (isMqttConnected()) {
    server.sendContent(F("      <span class=\"pill ok\"><span class=\"dot\"></span><span data-es=\"MQTT Conectado\">MQTT Connected</span></span>\n"));
  } else if (isMqttConfigured()) {
    server.sendContent(F("      <span class=\"pill warn\"><span class=\"dot\"></span><span data-es=\"MQTT Desconectado\">MQTT Disconnected</span></span>\n"));
  } else {
    server.sendContent(F("      <span class=\"pill\"><span class=\"dot\"></span><span data-es=\"MQTT Sin configurar\">MQTT Unconfigured</span></span>\n"));
  }
  server.sendContent(F("      <span class=\"pill\">v"));
  server.sendContent(FW_VERSION);
  server.sendContent(F("</span>\n"));

  server.sendContent_P(V2_HEAD_D);
  if (active == V2_TAB_MQTT) server.sendContent(F(" class=\"active\""));
  server.sendContent_P(V2_NAV_LOG);
  if (active == V2_TAB_LOG) server.sendContent(F(" class=\"active\""));
  server.sendContent_P(V2_NAV_OTA);
  if (active == V2_TAB_OTA) server.sendContent(F(" class=\"active\""));
  server.sendContent_P(V2_NAV_END);
}

static void sendV2SubpageEnd(PGM_P extraScript = nullptr) {
  if (extraScript) server.sendContent_P(extraScript);
  server.sendContent_P(V2_FOOT_END);
  server.sendContent(F(""));
}

static void handleLog() {
  if (server.hasArg("format") && server.arg("format") == "json") {
    WiFiClient client = server.client();
    client.print(F("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-cache\r\nConnection: close\r\n\r\n["));
    bool first = true;
    if (logcount != -1) {
      for (int i = 0; i < 21; i++) {
        int idx = logcount - i;
        while (idx < 0) idx += 21;
        if (Logging[idx].timeStamp > 0) {
          if (!first) client.write(',');
          first = false;
          client.print(F("{\"time\":"));
          writeJsonEscaped(client, Logging[idx].formatedTime);
          client.print(F(",\"msg\":"));
          writeJsonEscaped(client, Logging[idx].Message);
          client.write('}');
        }
      }
    }
    client.write(']');
    client.stop();
    return;
  }

  if ((server.hasArg("raw") && server.arg("raw") == "1") ||
      (server.hasArg("format") && server.arg("format") == "text")) {
    server.sendHeader(F("Cache-Control"), F("no-cache"));
    server.sendHeader(F("Connection"), F("close"));
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, F("text/plain; charset=utf-8"), F(""));
    if (logcount != -1) {
      for (int i = 0; i < 21; i++) {
        int idx = logcount - i;
        while (idx < 0) idx += 21;
        if (Logging[idx].timeStamp > 0) {
          server.sendContent(Logging[idx].formatedTime);
          server.sendContent(F("  "));
          server.sendContent(Logging[idx].Message);
          server.sendContent(F("\n"));
        }
      }
    }
    server.sendContent(F(""));
    return;
  }

  uint8_t entryCount = 0;
  if (logcount != -1) {
    for (int i = 0; i < 21; i++) {
      int idx = logcount - i;
      while (idx < 0) idx += 21;
      if (Logging[idx].timeStamp > 0) entryCount++;
    }
  }

  sendV2SubpageStart(V2_TAB_LOG, F("System Log"), F("Gateway runtime log"), F("Registro interno del gateway"));

  char cntBuf[8];
  snprintf_P(cntBuf, sizeof(cntBuf), PSTR("%u"), (unsigned)entryCount);

  server.sendContent(F("  <div class=\"card\">\n"
                       "    <div class=\"card-hdr\">\n"
                       "      <div>\n"
                       "        <div class=\"card-title\"><span data-es=\"Registro del sistema\">System Log</span> <span id=\"logCnt\" class=\"pill info\">"));
  server.sendContent(cntBuf);
  server.sendContent(F("</span></div>\n"
                       "        <div class=\"card-sub\" data-es=\"Últimas 21 entradas en memoria del ESP8266\">Latest 21 ring-buffer entries from ESP8266</div>\n"
                       "      </div>\n"
                       "      <div class=\"toolbar\">\n"
                       "        <label class=\"switch-inline\"><input id=\"autoRef\" type=\"checkbox\" checked> <span data-es=\"Auto (5s)\">Auto (5s)</span></label>\n"
                       "        <button class=\"btn btn-sm\" type=\"button\" onclick=\"refreshLog()\" data-es=\"Actualizar\">Refresh</button>\n"
                       "        <button class=\"btn btn-sm\" type=\"button\" onclick=\"copyLog()\" data-es=\"Copiar\">Copy</button>\n"
                       "        <a class=\"btn btn-sm\" href=\"/log?format=text\" data-es=\"Texto plano\">Raw text</a>\n"
                       "      </div>\n"
                       "    </div>\n"
                       "    <div id=\"logBody\" class=\"term\">\n"));

  if (entryCount == 0) {
    server.sendContent(F("      <div class=\"log-empty\" data-es=\"Todavía no hay entradas en el registro\">No log entries yet</div>\n"));
  } else {
    for (int i = 0; i < 21; i++) {
      int idx = logcount - i;
      while (idx < 0) idx += 21;
      if (Logging[idx].timeStamp > 0) {
        server.sendContent(F("      <div class=\"log-row\"><span class=\"log-ts mono\">"));
        sendHtmlEscaped(Logging[idx].formatedTime);
        server.sendContent(F("</span><span class=\"log-msg mono\">"));
        sendHtmlEscaped(Logging[idx].Message);
        server.sendContent(F("</span></div>\n"));
      }
    }
  }

  server.sendContent(F("    </div>\n  </div>\n"));
  sendV2SubpageEnd(V2_LOG_SCRIPT);
}

class WebOutput : public IOutput {
  WiFiClient* c;
  char* buffer;
  int bufferCap;
  int bufferLen;

public:
  WebOutput(WiFiClient* a_c) {
    c = a_c;
    buffer = g_jsonOutBuf;
    bufferCap = PRINTF_BUF;
    bufferLen = 0;
    buffer[0] = '\0';
  }

  void write(const char* str) override {
    int len = strlen(str);
    if (len < (bufferCap / 2)) {
      if (bufferLen + len < bufferCap) {
        memcpy(buffer + bufferLen, str, len + 1);
        bufferLen += len;
        return;
      }
    }

    flush();
    c->write(str, len);
    yield();
  }

  void flush() {
    if (bufferLen) {
      c->write((const uint8_t*)buffer, bufferLen);
      buffer[0] = '\0';
      bufferLen = 0;
    }
  }
};

static void handleStatus() {
  WiFiClient client = server.client();

  client.print("HTTP/1.1 200 OK\r\n");
  client.print("Content-Type: text/plain\r\n");
  client.print("Connection: close\r\n");
  client.print("\r\n");

  WebOutput out(&client);
  pm.dumpToJson(&out);
  out.flush();

  client.stop();
}

static void handleReboot() {
  sendRedirectRoot();
  doReboot = 1;
}

static void handleNotFound() {
  if (server.hasHeader("Accept") && server.header("Accept").indexOf(F("text/html")) >= 0) {
    sendV2SubpageStart(V2_TAB_NONE, F("404 Not Found"), F("Page not found"), F("Página no encontrada"), 404);
    server.sendContent(F("  <div class=\"card\">\n"
                         "    <div class=\"card-hdr\">\n"
                         "      <div>\n"
                         "        <div class=\"card-title\"><span class=\"pill err\">404</span> <span data-es=\"Página no encontrada\">Page not found</span></div>\n"
                         "        <div class=\"card-sub\" data-es=\"La ruta solicitada no existe en este gateway.\">The requested path does not exist on this gateway.</div>\n"
                         "      </div>\n"
                         "    </div>\n"
                         "    <div class=\"btn-row\"><a class=\"btn btn-primary\" href=\"/\" data-es=\"← Volver al panel\">&larr; Back to Panel</a></div>\n"
                         "  </div>\n"));
    sendV2SubpageEnd();
    return;
  }
  server.sendHeader("Connection", "close");
  server.send(404, "text/plain", "Not found");
}

// v2.1.3: diagnóstico de la tabla de nombres de zona (issue #1).
// Muestra solo los nombres (hex + texto decodificado), el modelo y la EPROM.
// No expone teléfonos, códigos ni otros datos de la EEPROM. Misma exposición que el resto de la web.
static void handleZoneNamesDiag() {
  server.sendHeader(F("Cache-Control"), F("no-cache"));
  server.sendHeader(F("Connection"), F("close"));
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, F("text/plain; charset=utf-8"), F(""));

  char line[128];
  const int ptype = pm.getPanelType();
  snprintf_P(line, sizeof(line), PSTR("PowerMaxEsp8266-V2 %s\nPanel: %s (type %d, model %d)\nEPROM: %s\nSoftware: %s\n"),
             FW_VERSION,
             ptype >= 0 ? pm.GetStrPmaxPanelType(ptype) : "unknown",
             ptype, pm.getModelType(),
             pm.getPanelEprom()[0] ? pm.getPanelEprom() : "-",
             pm.getPanelSoftware()[0] ? pm.getPanelSoftware() : "-");
  server.sendContent(line);
  snprintf_P(line, sizeof(line), PSTR("panel_lang: %s\nswedish_detected: %s\nactive_table: %s\nconfig_parsed: %s\n\n"),
             zoneTextSettingKey(panel_lang),
             zoneTextSwedishDetected() ? "yes" : "no",
             zoneTextUseSwedishTable() ? "swedish" : "generic",
             pm.isConfigParsed() ? "yes" : "no");
  server.sendContent(line);
  server.sendContent(F("idx  hex                                              | decoded\n"));

  unsigned char entry[16];
  char decoded[ZONE_NAME_UTF8_SIZE];
  int shown = 0;
  for (int i = 0; i < 32; i++) {
    memset(entry, 0, sizeof(entry));
    if (pm.readZoneNameTableEntry(i, entry) != 16) continue;
    shown++;
    int n = snprintf_P(line, sizeof(line), PSTR("%02d   "), i);
    for (int b = 0; b < 16; b++) {
      n += snprintf_P(line + n, sizeof(line) - n, PSTR("%02X "), entry[b]);
    }
    decodeZoneName((const char*)entry, decoded, sizeof(decoded));
    server.sendContent(line);
    server.sendContent(F("| "));
    server.sendContent(decoded);
    server.sendContent(F("\n"));
    yield();
  }
  if (shown == 0) server.sendContent(F("(zone name table not downloaded yet)\n"));
  server.sendContent(F(""));
}

static void handleMqttConfig() {
  sendV2SubpageStart(V2_TAB_MQTT, F("MQTT Configuration"), F("Broker & Home Assistant settings"), F("Ajustes del broker MQTT y Home Assistant"));

  if (server.hasArg("saved")) {
    server.sendContent(F("  <div class=\"banner ok\"><svg class=\"ico\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"><polyline points=\"20 6 9 17 4 12\"/></svg>"
                         "<span data-es=\"Configuración guardada en LittleFS. Reconectando con el broker MQTT...\">Configuration saved to LittleFS. Reconnecting to MQTT broker...</span></div>\n"));
  }

  server.sendContent(F("  <div class=\"card\">\n"
                       "    <div class=\"card-hdr\">\n"
                       "      <div>\n"
                       "        <div class=\"card-title\" data-es=\"Configuración MQTT\">MQTT Configuration</div>\n"
                       "        <div class=\"card-sub\" data-es=\"Parámetros de conexión al broker y código local para Home Assistant\">Broker connection parameters and local Home Assistant alarm code</div>\n"
                       "      </div>\n"
                       "    </div>\n"
                       "    <form method=\"POST\" action=\"/mqttconfig/save\">\n"
                       "      <div class=\"fgrid-host\" style=\"margin-bottom:14px\">\n"
                       "        <div class=\"field\">\n"
                       "          <label for=\"mqttServer\" data-es=\"Servidor MQTT\">MQTT Server</label>\n"
                       "          <input id=\"mqttServer\" type=\"text\" name=\"mqtt_server\" maxlength=\"39\" placeholder=\"mqtt.local\" value=\""));
  sendHtmlEscaped(mqtt_server);
  server.sendContent(F("\">\n"
                       "        </div>\n"
                       "        <div class=\"field\">\n"
                       "          <label for=\"mqttPort\" data-es=\"Puerto MQTT\">MQTT Port</label>\n"
                       "          <input id=\"mqttPort\" type=\"number\" name=\"mqtt_port\" maxlength=\"5\" min=\"1\" max=\"65535\" value=\""));
  sendHtmlEscaped(mqtt_port);
  server.sendContent(F("\">\n"
                       "        </div>\n"
                       "      </div>\n"
                       "      <div class=\"fgrid\" style=\"margin-bottom:14px\">\n"
                       "        <div class=\"field\">\n"
                       "          <label for=\"mqttUser\" data-es=\"Usuario MQTT\">MQTT User</label>\n"
                       "          <input id=\"mqttUser\" type=\"text\" name=\"mqtt_user\" maxlength=\"39\" autocomplete=\"username\" value=\""));
  sendHtmlEscaped(mqtt_user);
  server.sendContent(F("\">\n"
                       "        </div>\n"
                       "        <div class=\"field\">\n"
                       "          <label for=\"mqttPass\" data-es=\"Contraseña MQTT\">MQTT Password</label>\n"
                       "          <div class=\"pw-wrap\">\n"
                       "            <input id=\"mqttPass\" type=\"password\" name=\"mqtt_pass\" maxlength=\"39\" autocomplete=\"new-password\" value=\"\""));
  if (mqtt_pass[0] != '\0') server.sendContent(F(" placeholder=\"•••••••• (leave blank to keep current)\" data-es-ph=\"•••••••• (dejar vacío para mantener la actual)"));
  else server.sendContent(F(" placeholder=\"Optional\" data-es-ph=\"Opcional"));
  server.sendContent(F("\">\n"
                       "            <button class=\"pw-btn\" type=\"button\" onclick=\"togglePw()\" aria-label=\"Show password\"><svg class=\"ico\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"><path d=\"M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z\"/><circle cx=\"12\" cy=\"12\" r=\"3\"/></svg></button>\n"
                       "          </div>\n"
                       "        </div>\n"
                       "      </div>\n"
                       "      <div class=\"fgrid\">\n"
                       "        <div class=\"field\">\n"
                       "          <label for=\"mqttClient\" data-es=\"Client ID MQTT\">MQTT Client ID</label>\n"
                       "          <input id=\"mqttClient\" type=\"text\" name=\"mqtt_client\" maxlength=\"39\" value=\""));
  sendHtmlEscaped(mqtt_client);
  server.sendContent(F("\">\n"
                       "          <small data-es=\"Si se deja vacío se genera automáticamente desde la MAC\">Leave blank to auto-generate from device MAC</small>\n"
                       "        </div>\n"
                       "        <div class=\"field\">\n"
                       "          <label for=\"haCode\" data-es=\"Código Home Assistant (local, nunca se envía por MQTT)\">Home Assistant Code (local, never sent via MQTT)</label>\n"
                       "          <input id=\"haCode\" type=\"text\" name=\"ha_code\" maxlength=\"9\" placeholder=\"e.g. 1234\" data-es-ph=\"ej. 1234\" value=\""));
  sendHtmlEscaped(ha_code);
  server.sendContent(F("\">\n"
                       "          <small data-es=\"Opcional: PIN requerido por la tarjeta de alarma en Home Assistant\">Optional PIN required by Home Assistant alarm panel card</small>\n"
                       "        </div>\n"
                       "        <div class=\"field\">\n"
                       "          <label for=\"haPrefix\" data-es=\"Prefijo topic HA Auto-Discovery\">HA Discovery Topic Prefix</label>\n"
                       "          <input id=\"haPrefix\" type=\"text\" name=\"ha_discovery_prefix\" maxlength=\"32\" placeholder=\"homeassistant\" value=\""));
  sendHtmlEscaped(ha_discovery_prefix);
  server.sendContent(F("\">\n"
                       "          <small data-es=\"Por defecto homeassistant. Dejar vacío para desactivar\">Default homeassistant. Leave blank to disable</small>\n"
                       "        </div>\n"
                       "      </div>\n"));
  server.sendContent(F("      <label class=\"toggle-row\">\n"
                       "        <div>\n"
                       "          <strong data-es=\"Modo compatibilidad Domoticz (publicar selector de modo de alarma y nombres compatibles)\">Domoticz compatibility mode (publish Alarm Mode select switch &amp; legacy naming)</strong>\n"
                       "        </div>\n"
                       "        <span class=\"sw\"><input type=\"checkbox\" name=\"ha_domoticz_compat\" value=\"true\""));
  if (ha_domoticz_compat) server.sendContent(F(" checked"));
  server.sendContent(F("><span class=\"sw-trk\"></span></span>\n"
                       "      </label>\n"));
  // v2.1.3: selector "Idioma de la central" para decodificar nombres de zona (issue #1)
  server.sendContent(F("      <div class=\"field\" style=\"margin-top:14px\">\n"
                       "        <label for=\"panelLang\" data-es=\"Idioma de la central (nombres de zona)\">Panel language (zone names)</label>\n"
                       "        <select id=\"panelLang\" name=\"panel_lang\">\n"));
  {
    const char* keys[3] = {"auto", "sv", "generic"};
    const __FlashStringHelper* labels[3] = {
      F("<span data-es=\"Automático (detecta centrales suecas)\">Auto (detects Swedish panels)</span>"),
      F("<span data-es=\"Sueco\">Swedish</span>"),
      F("<span data-es=\"Genérico / Latin-1\">Generic / Latin-1</span>")
    };
    for (int i = 0; i < 3; i++) {
      server.sendContent(F("          <option value=\""));
      server.sendContent(keys[i]);
      server.sendContent(F("\""));
      if (panel_lang == (uint8_t)i) server.sendContent(F(" selected"));
      server.sendContent(F(">"));
      server.sendContent(labels[i]);
      server.sendContent(F("</option>\n"));
    }
  }
  server.sendContent(F("        </select>\n"
                       "        <small data-es=\"Auto aplica la tabla sueca solo si los nombres de la central parecen suecos.\">Auto applies the Swedish table only if the panel names look Swedish.</small>\n"
                       "        <small><a href=\"/zonenames\" data-es=\"Ver tabla de nombres en hexadecimal\">View zone-name table in hex</a></small>\n"
                       "      </div>\n"));

  server.sendContent(F("      <label class=\"toggle-row\">\n"
                       "        <div>\n"
                       "          <strong data-es=\"Retener mensajes MQTT (retain)\">Retain MQTT messages</strong>\n"
                       "          <span data-es=\"Mantiene el último estado publicado en el broker al reconectar clientes\">Keeps the last published state on the broker for new subscribers</span>\n"
                       "        </div>\n"
                       "        <span class=\"sw\"><input type=\"checkbox\" name=\"mqtt_retain\" value=\"true\""));
  if (mqtt_retain) server.sendContent(F(" checked"));
  server.sendContent(F("><span class=\"sw-trk\"></span></span>\n"
                       "      </label>\n"
                       "      <div class=\"btn-row\">\n"
                       "        <button class=\"btn btn-primary\" type=\"submit\"><svg class=\"ico\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"><path d=\"M19 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h11l5 5v11a2 2 0 0 1-2 2z\"/><polyline points=\"17 21 17 13 7 13 7 21\"/><polyline points=\"7 3 7 8 15 8\"/></svg><span data-es=\"Guardar y reconectar\">Save &amp; Reconnect</span></button>\n"
                       "        <a class=\"btn\" href=\"/\" data-es=\"← Volver al panel\">&larr; Back to Panel</a>\n"
                       "      </div>\n"
                       "    </form>\n"
                       "  </div>\n"));

  sendV2SubpageEnd(V2_MQTT_SCRIPT);
}

// ============================================================================
// Unified V2 Web OTA Updater (/update GET + POST, curl -F compatible)
// ============================================================================

static void handleUpdateGet() {
  sendV2SubpageStart(V2_TAB_OTA, F("Web OTA Update"), F("Firmware upload over HTTP"), F("Actualización de firmware por HTTP"));

  char numBuf[32];
  String ipStr = WiFi.localIP().toString();

  server.sendContent(F("  <div class=\"card\">\n"
                       "    <div class=\"card-hdr\">\n"
                       "      <div>\n"
                       "        <div class=\"card-title\" data-es=\"Actualización de Firmware (Web OTA)\">Firmware Update (Web OTA)</div>\n"
                       "        <div class=\"card-sub\" data-es=\"Sube un binario .bin compilado para esta placa ESP8266\">Upload a compiled .bin firmware image for this ESP8266 board</div>\n"
                       "      </div>\n"
                       "    </div>\n"
                       "    <div class=\"kv-strip\">\n"
                       "      <div class=\"kv-box\"><small data-es=\"Versión actual\">Current Version</small><strong class=\"mono\">v"));
  server.sendContent(FW_VERSION);
  server.sendContent(F("</strong></div>\n"
                       "      <div class=\"kv-box\"><small data-es=\"Espacio OTA libre\">Free OTA Space</small><strong class=\"mono\">"));
  snprintf_P(numBuf, sizeof(numBuf), PSTR("%u KB"), (unsigned)(ESP.getFreeSketchSpace() / 1024U));
  server.sendContent(numBuf);
  server.sendContent(F("</strong></div>\n"
                       "      <div class=\"kv-box\"><small data-es=\"Tamaño Flash\">Flash Size</small><strong class=\"mono\">"));
  snprintf_P(numBuf, sizeof(numBuf), PSTR("%u MB"), (unsigned)(ESP.getFlashChipRealSize() / (1024U * 1024U)));
  server.sendContent(numBuf);
  server.sendContent(F("</strong></div>\n"
                       "      <div class=\"kv-box\"><small data-es=\"Dirección IP\">IP Address</small><strong class=\"mono\">"));
  sendHtmlEscaped(ipStr.c_str());
  server.sendContent(F("</strong></div>\n"
                       "    </div>\n"
                       "    <div class=\"banner warn\"><svg class=\"ico\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"><path d=\"M10.29 3.86L1.82 18a2 2 0 0 0 1.71 3h16.94a2 2 0 0 0 1.71-3L13.71 3.86a2 2 0 0 0-3.42 0z\"/><line x1=\"12\" y1=\"9\" x2=\"12\" y2=\"13\"/><line x1=\"12\" y1=\"17\" x2=\"12.01\" y2=\"17\"/></svg>"
                       "<span data-es=\"No desconectes la alimentación ni cierres esta página mientras se flashea el firmware.\">Do not disconnect power or close this page while flashing firmware.</span></div>\n"
                       "    <div id=\"otaResult\" class=\"banner\" style=\"display:none\"></div>\n"
                       "    <form id=\"otaForm\" method=\"POST\" action=\"/update\" enctype=\"multipart/form-data\">\n"
                       "      <label id=\"dropzone\" class=\"dropzone\" for=\"fwFile\">\n"
                       "        <input id=\"fwFile\" type=\"file\" name=\"firmware\" accept=\".bin,.bin.gz\">\n"
                       "        <div class=\"dz-ico\"><svg class=\"ico-lg\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"><path d=\"M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4\"/><polyline points=\"17 8 12 3 7 8\"/><line x1=\"12\" y1=\"3\" x2=\"12\" y2=\"15\"/></svg></div>\n"
                       "        <div class=\"dz-title\" data-es=\"Arrastra aquí firmware.bin o haz clic para seleccionar\">Drop firmware.bin here or click to browse</div>\n"
                       "        <div class=\"dz-sub\" data-es=\"Formatos admitidos: .bin / .bin.gz (NodeMCU v2, Wemos D1 Mini)\">Supported formats: .bin / .bin.gz (NodeMCU v2, Wemos D1 Mini)</div>\n"
                       "      </label>\n"
                       "      <div id=\"fileChip\" class=\"file-chip\"><span id=\"fileName\" class=\"mono\"></span><span id=\"fileSize\" class=\"pill ok mono\"></span></div>\n"
                       "      <div id=\"progBox\" class=\"prog-box\">\n"
                       "        <div class=\"prog-meta\"><span id=\"progStatus\">Uploading...</span><span id=\"progPct\" class=\"mono\">0%</span></div>\n"
                       "        <div class=\"prog-trk\"><div id=\"progBar\" class=\"prog-bar\"></div></div>\n"
                       "      </div>\n"
                       "      <div class=\"btn-row\">\n"
                       "        <button id=\"btnFlash\" class=\"btn btn-primary\" type=\"submit\" disabled><svg class=\"ico\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"><polyline points=\"17 8 12 3 7 8\"/><line x1=\"12\" y1=\"3\" x2=\"12\" y2=\"15\"/><path d=\"M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4\"/></svg><span data-es=\"Flashear firmware\">Flash Firmware</span></button>\n"
                       "        <a class=\"btn\" href=\"/\" data-es=\"← Volver al panel\">&larr; Back to Panel</a>\n"
                       "      </div>\n"
                       "    </form>\n"
                       "  </div>\n"));

  sendV2SubpageEnd(V2_OTA_SCRIPT);
}

static void captureOtaError() {
  StreamString ss;
  Update.printError(ss);
  ss.trim();
  ss.toCharArray(g_dbgBuf, sizeof(g_dbgBuf));
  if (g_dbgBuf[0] == '\0') {
    strncpy(g_dbgBuf, "OTA update error", sizeof(g_dbgBuf) - 1);
    g_dbgBuf[sizeof(g_dbgBuf) - 1] = '\0';
  }
}

static void handleUpdateUpload() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    g_dbgBuf[0] = '\0';
    // Free heap for HTTP OTA (server must stay up: upload runs over it)
    if (clientMqtt.connected()) clientMqtt.disconnect();
#ifdef PM_ENABLE_TELNET_ACCESS
    if (telnetClient.connected()) telnetClient.stop();
    telnetServer.stop();
#endif
    WiFiUDP::stopAll();
    int command = (upload.name == F("filesystem")) ? U_FS : U_FLASH;
    size_t maxSpace = (command == U_FS)
                          ? ((size_t)&_FS_end - (size_t)&_FS_start)
                          : ((ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000);
    Update.runAsync(true);
    if (!Update.begin(maxSpace, command)) {
      captureOtaError();
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!Update.hasError() && g_dbgBuf[0] == '\0') {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        captureOtaError();
      }
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!Update.hasError() && g_dbgBuf[0] == '\0') {
      if (!Update.end(true)) {
        captureOtaError();
      }
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    // Aborted HTTP upload: never leave MQTT/Telnet down; restart cleanly
    if (Update.isRunning()) Update.end(true);
    delay(100);
    ESP.restart();
  }
  yield();
}

static void handleUpdatePostComplete() {
  bool ok = !Update.hasError() && g_dbgBuf[0] == '\0';
  bool isXhr = server.hasHeader("X-Requested-With") && server.header("X-Requested-With") == F("XMLHttpRequest");
  bool isCurl = server.hasHeader("User-Agent") && server.header("User-Agent").startsWith(F("curl/"));

  if (isXhr) {
    server.sendHeader(F("Connection"), F("close"));
    if (ok) {
      server.send(200, F("application/json"), F("{\"ok\":true}"));
      doReboot = 1;
    } else {
      char buf[140];
      snprintf_P(buf, sizeof(buf), PSTR("{\"ok\":false,\"error\":\"%s\"}"), g_dbgBuf);
      server.send(500, F("application/json"), buf);
    }
    return;
  }

  if (isCurl) {
    server.sendHeader(F("Connection"), F("close"));
    if (ok) {
      server.send(200, F("text/plain"), F("Update Success! Rebooting...\n"));
      doReboot = 1;
    } else {
      server.send(500, F("text/plain"), g_dbgBuf[0] ? g_dbgBuf : "Update failed");
    }
    return;
  }

  sendV2SubpageStart(V2_TAB_OTA, ok ? F("Update Successful") : F("Update Failed"),
                     F("Firmware upload over HTTP"), F("Actualización de firmware por HTTP"),
                     ok ? 200 : 500);
  if (ok) {
    server.sendContent(F("  <div class=\"card\">\n"
                         "    <div class=\"banner ok\"><span data-es=\"Firmware actualizado correctamente. Reiniciando el ESP8266...\">Firmware updated successfully. Rebooting ESP8266...</span></div>\n"
                         "    <div class=\"btn-row\"><a class=\"btn btn-primary\" href=\"/\" data-es=\"Volver al panel\">Back to Panel</a></div>\n"
                         "  </div>\n"
                         "  <script>setTimeout(function(){location.href='/';},12000);</script>\n"));
    doReboot = 1;
  } else {
    server.sendContent(F("  <div class=\"card\">\n"
                         "    <div class=\"banner err\"><span data-es=\"Error al actualizar el firmware: \">Firmware update failed: </span><strong class=\"mono\">"));
    sendHtmlEscaped(g_dbgBuf[0] ? g_dbgBuf : "Unknown error");
    server.sendContent(F("</strong></div>\n"
                         "    <div class=\"btn-row\"><a class=\"btn btn-primary\" href=\"/update\" data-es=\"Intentar de nuevo\">Try Again</a>"
                         "<a class=\"btn\" href=\"/\" data-es=\"← Volver al panel\">&larr; Back to Panel</a></div>\n"
                         "  </div>\n"));
  }
  sendV2SubpageEnd();
}

static void ensureMqttClientId() {
  if (mqtt_client[0] == '\0') {
    WiFi.macAddress(mac);
    snprintf_P(mqtt_client, sizeof(mqtt_client), PSTR("EspPowerMax_%02X%02X%02X%02X"),
               mac[2], mac[3], mac[4], mac[5]);
  }
}

static void handleMqttConfigSave() {
  if (!server.hasArg("mqtt_server") || !server.hasArg("mqtt_port")) {
    server.sendHeader("Connection", "close");
    server.send(400, "text/plain", "Missing parameters");
    return;
  }

  server.arg("mqtt_server").toCharArray(mqtt_server, sizeof(mqtt_server));
  server.arg("mqtt_port").toCharArray(mqtt_port, sizeof(mqtt_port));
  server.arg("mqtt_user").toCharArray(mqtt_user, sizeof(mqtt_user));
  if (server.arg("mqtt_pass").length() > 0) {
    server.arg("mqtt_pass").toCharArray(mqtt_pass, sizeof(mqtt_pass));
  }
  server.arg("mqtt_client").toCharArray(mqtt_client, sizeof(mqtt_client));
  ensureMqttClientId();
  server.arg("ha_code").toCharArray(ha_code, sizeof(ha_code));
  mqtt_retain = server.hasArg("mqtt_retain");
  if (server.hasArg("ha_discovery_prefix")) {
    server.arg("ha_discovery_prefix").toCharArray(ha_discovery_prefix, sizeof(ha_discovery_prefix));
    sanitizeHaPrefix(ha_discovery_prefix);
  }
  ha_domoticz_compat = server.hasArg("ha_domoticz_compat");
  // v2.1.3: idioma de la central; si cambia se vuelve a publicar el discovery
  if (server.hasArg("panel_lang")) {
    panel_lang = zoneTextParseSetting(server.arg("panel_lang").c_str());
    zoneTextSetSetting(panel_lang);
  }
  haDiscoveryPublished = false;
  haDiscoveryInProgress = false;
  haDiscoveryStep = 0;

  if (!saveConfigToFS()) {
    server.sendHeader("Connection", "close");
    server.send(500, "text/plain", "Failed to save config");
    return;
  }

  addLog(F("MQTT config saved via web UI"));

  clientMqtt.disconnect();
  setupMqtt();
  connectMqtt();

  server.sendHeader("Connection", "close");
  server.sendHeader("Location", "/mqttconfig?saved=1", true);
  server.send(302, "text/plain", "");
}

// ============================================================================
// Telnet & LAN broadcast
// ============================================================================

#ifdef PM_ENABLE_TELNET_ACCESS
static void handleNewTelnetClients() {
  if (telnetClient.connected() && telnetLastActivityMs > 0 &&
      (millis() - telnetLastActivityMs > TELNET_IDLE_TIMEOUT_MS)) {
    telnetClient.stop();
    telnetLastActivityMs = 0;
  }
  if (telnetServer.hasClient()) {
    if (telnetClient.connected()) {
      WiFiClient newClient = telnetServer.accept();
      newClient.stop();
    } else {
      telnetClient = telnetServer.accept();
      telnetClient.setNoDelay(true);
      telnetLastActivityMs = millis();
    }
  }
}

static void runDirectRelayLoop() {
  while (telnetClient.connected()) {
    ESP.wdtFeed();
    bool wait = true;
    unsigned char buffer[256];
    int readCnt = 0;

    while (readCnt < 256) {
      if (Serial.available()) {
        buffer[readCnt] = Serial.read();
        readCnt++;
        wait = false;
      } else {
        break;
      }
    }

    if (readCnt > 0) {
      telnetClient.write((const uint8_t*)buffer, readCnt);
    }

    if (telnetClient.available()) {
      Serial.write(telnetClient.read());
      wait = false;
    }

    if (wait) {
      delay(10);
    }
  }
}

static void handleTelnetRequests(PowerMaxAlarm* pmax) {
  if (telnetClient.connected() && telnetClient.available()) {
    telnetLastActivityMs = millis();
    char c = telnetClient.read();

    if (pmax->isConfigParsed() == false &&
        (c == 'h' || c == 'a' || c == 'd')) {
      return;
    }

#ifdef PM_ALLOW_CONTROL
    if (c == 'h') {
      DEBUG(LOG_NOTICE, "Arming home");
      pmax->sendCommand(Pmax_ARMHOME);
    } else if (c == 'd') {
      DEBUG(LOG_NOTICE, "Disarm");
      pmax->sendCommand(Pmax_DISARM);
    } else if (c == 'a') {
      DEBUG(LOG_NOTICE, "Arming away");
      pmax->sendCommand(Pmax_ARMAWAY);
    } else if (c == 'D') {
      DEBUG(LOG_NO_FILTER, "Direct relay enabled, disconnect to stop...");
      runDirectRelayLoop();
    }
#endif

    if (c == 'g') {
      DEBUG(LOG_NOTICE, "Get Event log");
      pmax->sendCommand(Pmax_GETEVENTLOG);
    } else if (c == 't') {
      DEBUG(LOG_NOTICE, "Restore comms");
      pmax->sendCommand(Pmax_RESTORE);
    } else if (c == 'v') {
      DEBUG(LOG_NOTICE, "Exit Download mode");
      pmax->sendCommand(Pmax_DL_EXIT);
    } else if (c == 'r') {
      DEBUG(LOG_NOTICE, "Request Status Update");
      pmax->sendCommand(Pmax_REQSTATUS);
    } else if (c == 'j') {
      ConsoleOutput out;
      pmax->dumpToJson(&out);
    } else if (c == 'c') {
      DEBUG(LOG_NOTICE, "Exiting...");
      telnetClient.stop();
    } else if (c == 'C') {
      DEBUG(LOG_NOTICE, "Reseting...");
      ESP.reset();
    } else if (c == 'p') {
      telnetDbgLevel = LOG_DEBUG;
      DEBUG(LOG_NOTICE, "Debug Logs enabled type 'P' (capital) to disable");
    } else if (c == 'P') {
      telnetDbgLevel = LOG_NO_FILTER;
      DEBUG(LOG_NO_FILTER, "Debug Logs disabled");
    } else if (c == 'H') {
      DEBUG(LOG_NO_FILTER, "Free Heap: %u", ESP.getFreeHeap());
    } else if (c == '?') {
      DEBUG(LOG_NO_FILTER, "Allowed commands:");
      DEBUG(LOG_NO_FILTER, "\t c - exit");
      DEBUG(LOG_NO_FILTER, "\t C - reset device");
      DEBUG(LOG_NO_FILTER, "\t p - output debug messages");
      DEBUG(LOG_NO_FILTER, "\t P - stop outputing debug messages");
#ifdef PM_ALLOW_CONTROL
      DEBUG(LOG_NO_FILTER, "\t h - Arm Home");
      DEBUG(LOG_NO_FILTER, "\t d - Disarm");
      DEBUG(LOG_NO_FILTER, "\t a - Arm Away");
      DEBUG(LOG_NO_FILTER, "\t D - Direct mode (relay all bytes from client to PMC and back with no processing, close connection to exit");
#endif
      DEBUG(LOG_NO_FILTER, "\t g - Get Event Log");
      DEBUG(LOG_NO_FILTER, "\t t - Restore Comms");
      DEBUG(LOG_NO_FILTER, "\t v - Exit download mode");
      DEBUG(LOG_NO_FILTER, "\t r - Request Status Update");
      DEBUG(LOG_NO_FILTER, "\t j - Dump Application Status to JSON");
      DEBUG(LOG_NO_FILTER, "\t H - Get free heap");
    }
  }
}
#endif

#ifdef PM_ENABLE_LAN_BROADCAST
static void broadcastPacketOnLan(const PlinkBuffer* commandBuffer, bool packetOk) {
  udp.beginPacketMulticast(PM_LAN_BROADCAST_IP, PM_LAN_BROADCAST_PORT, WiFi.localIP());
  udp.write("{ data: [");
  for (int ix = 0; ix < commandBuffer->size; ix++) {
    char szDigit[20];
    sprintf(szDigit, "%02x", commandBuffer->buffer[ix]);
    if (ix + 1 != commandBuffer->size) {
      strcat(szDigit, ", ");
    }
    udp.write(szDigit);
  }

  udp.write("], ok: ");
  udp.write(packetOk ? "true" : "false");

  char szTmp[50];
  sprintf(szTmp, ", seq: %u }", packetCnt++);
  udp.write(szTmp);
  udp.endPacket();
}
#endif

// ============================================================================
// Serial handler (exact original timings preserved)
// ============================================================================

static bool serialHandler(PowerMaxAlarm* pmax) {
  bool packetHandled = false;

  PlinkBuffer commandBuffer;
  memset(&commandBuffer, 0, sizeof(commandBuffer));

  char oneByte = 0;
  while (os_pmComPortRead(&oneByte, 1) == 1) {
    // wait for the preamble
    if (commandBuffer.size == 0 && oneByte != 0x0D)
      continue;

    if (commandBuffer.size < (MAX_BUFFER_SIZE - 1)) {
      *(commandBuffer.size + commandBuffer.buffer) = oneByte;
      commandBuffer.size++;

      if (oneByte == 0x0A) { // postamble received
        if (PowerMaxAlarm::isBufferOK(&commandBuffer)) {
          DEBUG(LOG_INFO, "--- new packet %d ----", millis());

#ifdef PM_ENABLE_LAN_BROADCAST
          broadcastPacketOnLan(&commandBuffer, true);
#endif

          packetHandled = true;
          pmax->handlePacket(&commandBuffer);
          commandBuffer.size = 0;
          break;
        }
      }
    } else {
      DEBUG(LOG_WARNING, "Packet too big detected");
    }
  }

  if (commandBuffer.size > 0) {
#ifdef PM_ENABLE_LAN_BROADCAST
    broadcastPacketOnLan(&commandBuffer, false);
#endif
    packetHandled = true;
    DEBUG(LOG_WARNING, "Passing invalid packet to packetManager");
    pmax->handlePacket(&commandBuffer);
  }

  return packetHandled;
}

// ============================================================================
// setup() and loop()
// ============================================================================

void setup(void) {
  Serial.begin(9600);

  createFS();
  wifiManagerSetup();

  WiFi.setAutoReconnect(true);
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart) < 30000UL) {
    delay(500);
  }
  if (WiFi.status() != WL_CONNECTED) {
    addLog(F("Failling to connect to the wifi network, rebooting..."));
    ESP.restart();
  }

  // Native ESP8266 SNTP with Europe/Madrid TZ
  configTime(NTP_TZ_INFO, NTP_SERVER);
  unsigned long ntpStart = millis();
  while (!isTimeSynced() && (millis() - ntpStart) < 10000UL) {
    delay(250);
  }

  if (isTimeSynced()) {
    addLog("NTP date updated : " + getFormattedLocalTime());
  } else {
    addLog(F("Failing to get date from NTP"));
  }

  // Web routes (PROGMEM gzipped UI + new API + all legacy GET/POST endpoints preserved)
  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.on("/sysinfo", HTTP_GET, handleSysInfo);
  server.on("/events", HTTP_GET, handleEvents);
  server.on("/getevents", HTTP_GET, handleGetEvents);
  server.on("/reboot", handleReboot);
  server.on("/wm", handlewm);
  server.on("/time", handleTime);

  server.on("/armaway", handleArmaway);
  server.on("/armhome", handleArmHome);
  server.on("/disarm", handleDisarm);

  server.on("/mqttconfig", HTTP_GET, handleMqttConfig);
  server.on("/mqttconfig/save", HTTP_POST, handleMqttConfigSave);
  server.on("/zonenames", HTTP_GET, handleZoneNamesDiag);  // v2.1.3: diagnóstico de nombres de zona

  server.on("/log", handleLog);
  server.on("/inline", []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "this works as well");
  });

  // Collect headers used by V2 subpages (404 HTML negotiation + XHR/curl OTA)
  server.collectHeaders("Accept", "X-Requested-With", "User-Agent");

  // Unified V2 Web OTA updater at /update (preserves browser + curl -F compatibility)
  server.on("/update", HTTP_GET, handleUpdateGet);
  server.on("/update", HTTP_POST, handleUpdatePostComplete, handleUpdateUpload);

  server.onNotFound(handleNotFound);
  server.begin();

#ifdef PM_ENABLE_OTA_UPDATES
  ArduinoOTA.onStart([]() {
    otaInProgress = true;
    otaStartMs = millis();
    otaLastActivityMs = otaStartMs;
    server.stop();
    if (clientMqtt.connected()) clientMqtt.disconnect();
#ifdef PM_ENABLE_TELNET_ACCESS
    if (telnetClient.connected()) telnetClient.stop();
    telnetServer.stop();
#endif
    if (ArduinoOTA.getCommand() == U_FS) LittleFS.end();
    ESP.wdtFeed();
  });
  ArduinoOTA.onProgress([](unsigned int, unsigned int) {
    otaLastActivityMs = millis();
    ESP.wdtFeed();
  });
  ArduinoOTA.onEnd([]() { ESP.wdtFeed(); });
  ArduinoOTA.onError([](ota_error_t) {
    // Always recover cleanly (fresh heap, WebServer, MQTT, Telnet)
    delay(100);
    ESP.restart();
  });
  ArduinoOTA.begin();
#endif

#ifdef PM_ENABLE_TELNET_ACCESS
  telnetServer.begin();
  telnetServer.setNoDelay(true);
#endif

  // Keep default SLOW_PANEL_INIT_WAIT_TIME (10s) intact
  pm.init();

  // Auto-generate unique mqtt_client from MAC whenever empty
  ensureMqttClientId();

  setupMqtt();
  connectMqtt();
  heapBoot = ESP.getFreeHeap();
}


// ============================================================================
// v2.1.0: automatic panel event log fetch + MQTT troubles publisher
// ============================================================================
static bool isPanelIdleForEventLog() {
  if (!pm.isConfigParsed()) return false;
  if (pm.getAlarmState() != 0) return false;
  switch (pm.getStat()) {
    case SS_Disarm:
    case SS_Ready:
    case SS_Armed_Home:
    case SS_Armed_Away:
    case SS_Home_Bypass:
    case SS_Away_Bypass:
      return true;
    default:
      return false;
  }
}

static void handleAutoEventLog(unsigned long now_ms) {
  static unsigned long lastCheckMs = 0;
  if (now_ms - lastCheckMs < 5000UL) return;
  lastCheckMs = now_ms;

  if (!pm.isConfigParsed()) {
    configReadySinceMs = 0;
    return;
  }
  if (configReadySinceMs == 0) {
    configReadySinceMs = now_ms ? now_ms : 1;
    // First run ~30 s after PowerLink config becomes ready
    lastEventLogRequestMs = now_ms;
    autoEventLogNextDelayMs = AUTO_EVENTLOG_FIRST_DELAY_MS;
    return;
  }
  if (now_ms - lastEventLogRequestMs < autoEventLogNextDelayMs) return;

  if (!isPanelIdleForEventLog()) {
    // Not idle: retry in 60 s instead of skipping a whole 6 h period
    lastEventLogRequestMs = now_ms;
    autoEventLogNextDelayMs = AUTO_EVENTLOG_RETRY_MS;
    return;
  }

  panelEventWriteIdx = 0;
  panelEventCount = 0;
  pm.sendCommand(Pmax_GETEVENTLOG);
  lastEventLogRequestMs = now_ms;
  autoEventLogNextDelayMs = AUTO_EVENTLOG_INTERVAL_MS;
  addLog(F("Auto-requested panel event log (6h schedule)"));
}

// Fixed-size Print sink (no heap)
class FixedBufPrint : public Print {
 public:
  FixedBufPrint(char* buf, size_t cap) : _buf(buf), _cap(cap), _len(0), _overflow(false) { _buf[0] = 0; }
  size_t write(uint8_t c) override {
    if (_len + 1 >= _cap) { _overflow = true; return 0; }
    _buf[_len++] = (char)c;
    _buf[_len] = 0;
    return 1;
  }
  size_t length() const { return _len; }
  bool overflow() const { return _overflow; }
  void truncate(size_t len) { if (len < _len) { _len = len; _buf[_len] = 0; } _overflow = false; }
 private:
  char* _buf;
  size_t _cap;
  size_t _len;
  bool _overflow;
};

static uint32_t fnv1a32(const char* s, size_t n) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < n; i++) { h ^= (uint8_t)s[i]; h *= 16777619UL; }
  return h;
}

__attribute__((noinline)) static void publishTroublesIfChanged(unsigned long now_ms) {
  static unsigned long lastCheckMs = 0;
  if (now_ms - lastCheckMs < TROUBLES_CHECK_INTERVAL_MS) return;
  lastCheckMs = now_ms;

  if (!isMqttConnected()) { troublesPublishedValid = false; return; }
  if (!pm.isConfigParsed()) return;

  uint8_t totalCount = 0;
  forEachActiveTrouble([&](const char*, const char*, const char*, const char*) {
    totalCount++;
  });

  char* payload = g_jsonOutBuf;
  const size_t payloadCap = TROUBLES_PAYLOAD_MAX;
  // Reserve 20 bytes at end so we can always close "]}" (or ","truncated":true}") safely
  FixedBufPrint pp(payload, payloadCap - 20);
  pp.print(F("{\"flags_trouble\":"));
  pp.print(pm.isFlagSet(2) ? F("true") : F("false"));
  pp.print(F(",\"flags_alertInMemory\":"));
  pp.print(pm.isFlagSet(1) ? F("true") : F("false"));
  pp.print(F(",\"count\":"));
  pp.print(totalCount);
  pp.print(F(",\"items\":["));

  uint8_t emitted = 0;
  bool truncated = false;
  forEachActiveTrouble([&](const char* code, const char* severity, const char* title, const char* detail) {
    if (truncated) return;
    size_t mark = pp.length();
    if (emitted) pp.write(',');
    pp.print(F("{\"code\":"));     writeJsonEscaped(pp, code);
    pp.print(F(",\"severity\":")); writeJsonEscaped(pp, severity);
    pp.print(F(",\"title\":"));    writeJsonEscaped(pp, title);
    pp.print(F(",\"detail\":"));   writeJsonEscaped(pp, detail);
    pp.write('}');
    if (pp.overflow()) { pp.truncate(mark); truncated = true; return; }
    emitted++;
  });

  size_t len = pp.length();
  if (truncated) {
    len += snprintf_P(payload + len, payloadCap - len, PSTR("],\"truncated\":true}"));
  } else {
    len += snprintf_P(payload + len, payloadCap - len, PSTR("]}"));
  }

  uint32_t h = fnv1a32(payload, len);
  if (troublesPublishedValid && h == lastTroublesHash) return;
  if (clientMqtt.publish(MQTT_TROUBLES_TOPIC, payload, mqtt_retain)) {
    lastTroublesHash = h;
    troublesPublishedValid = true;
  }
}

void loop(void) {
  ESP.wdtFeed();

#ifdef PM_ENABLE_OTA_UPDATES
  ArduinoOTA.handle();
  if (otaInProgress) {
    unsigned long nowOta = millis();
    if ((unsigned long)(nowOta - otaLastActivityMs) >= OTA_STALL_TIMEOUT_MS ||
        (unsigned long)(nowOta - otaStartMs) >= OTA_MAX_DURATION_MS) {
      delay(100);
      ESP.restart();
    }
    return;
  }
#endif

  unsigned long now_ms = millis();

  // Service PowerMax UART first so incoming packets are drained before HTTP handling
  static unsigned long lastMsg = 0;
  if (serialHandler(&pm) == true) {
    lastMsg = millis();
    lastSerialCommOk = now_ms;
    serialCommWarned = false;
  }

  // Keep >300ms spacing between commands intact
  if (millis() - lastMsg > 300 || millis() < lastMsg) {
    pm.sendNextCommand();
  }

  server.handleClient();

  if (doReboot > 0) {
    doReboot = doReboot + 1;
  }
  if (doReboot > 100) {
    ESP.restart();
  }

  // WiFi reconnection monitoring
  if (now_ms - wifiLastCheck > WIFI_CHECK_INTERVAL) {
    wifiLastCheck = now_ms;
    if (WiFi.status() != WL_CONNECTED) {
      if (wifiLostSince == 0) {
        wifiLostSince = now_ms;
        addLog(F("WiFi disconnected, attempting reconnect..."));
      }
      WiFi.reconnect();
      if (now_ms - wifiLostSince > WIFI_REBOOT_TIMEOUT) {
        addLog(F("WiFi lost for >5min, rebooting..."));
        delay(100);
        ESP.restart();
      }
    } else {
      if (wifiLostSince != 0) {
        addLog("WiFi reconnected, IP: " + WiFi.localIP().toString());
        wifiLostSince = 0;
      }
    }
  }

  // Heap monitoring
  if (now_ms - lastHeapCheck > 30000) {
    lastHeapCheck = now_ms;
    uint32_t freeHeap = ESP.getFreeHeap();
    if (freeHeap < HEAP_CRITICAL_THRESHOLD) {
      addLog("CRITICAL: Free heap " + String(freeHeap) + " < " + String(HEAP_CRITICAL_THRESHOLD) + ", rebooting...");
      delay(100);
      ESP.restart();
    }
  }

  if (pm.restoreCommsIfLost()) {
    DEBUG(LOG_WARNING, "Connection lost. Sending RESTORE request.");
    addLog(F("Alarm connection lost. Sending RESTORE request."));
  }

  // Serial comm health monitoring
  if (lastSerialCommOk > 0) {
    unsigned long silentMs = now_ms - lastSerialCommOk;
    if (silentMs > SERIAL_COMM_WARN_INTERVAL && !serialCommWarned) {
      serialCommWarned = true;
      addLog("WARNING: No serial data from alarm for " + String(silentMs / 1000) + "s");
    }
    if (silentMs > SERIAL_COMM_RESTORE_INTERVAL && serialCommWarned) {
      addLog("Forcing RESTORE + REQSTATUS after " + String(silentMs / 1000) + "s silence");
      pm.sendCommand(Pmax_RESTORE);
      pm.sendCommand(Pmax_REQSTATUS);
      lastSerialCommOk = now_ms;
      serialCommWarned = false;
    }
  }

#ifdef PM_ENABLE_TELNET_ACCESS
  handleNewTelnetClients();
  handleTelnetRequests(&pm);
#endif

  // Deferred MQTT publishes
  if (deferredPublishStatFlags) {
    deferredPublishStatFlags = false;
    publishAlarmFlags();
    publishAlarmStat();
    publishAlarmStateHA();
  }
  if (deferredPublishSingleZone > 0) {
    unsigned char zid = deferredPublishSingleZone;
    deferredPublishSingleZone = 0;
    publishAlarmZone(zid);
    publishAlarmStateHA();
  }
  if (deferredPublishAllZones) {
    deferredPublishAllZones = false;
    staggeredZoneIndex = 1;
    staggeredZoneActive = true;
  }

  // Staggered zone publishing (one zone per loop iteration)
  if (staggeredZoneActive && staggeredZoneIndex > 0 && staggeredZoneIndex < MAX_ZONE_COUNT) {
    const Zone& z = pm.getAlarmZone(staggeredZoneIndex);
    if (z.enrolled) {
      publishAlarmZone(staggeredZoneIndex);
    }
    staggeredZoneIndex++;
    if (staggeredZoneIndex >= MAX_ZONE_COUNT) {
      staggeredZoneActive = false;
      staggeredZoneIndex = 0;
    }
  }

  // Staggered HA discovery (one item per loop iteration)
  if (haDiscoveryInProgress && haDiscoveryStep > 0 && ha_discovery_prefix[0] != '\0' && pm.isConfigParsed()) {
    if (haDiscoveryStep == 1) {
      publishHADiscoveryAlarmPanel();
      haDiscoveryStep = 2;
    } else if (haDiscoveryStep == 2) {
      publishHADiscoveryDiagnostics();
      haDiscoveryStep = 3;
    } else {
      int zoneIx = haDiscoveryStep - 2;
      if (zoneIx < MAX_ZONE_COUNT) {
        const Zone& z = pm.getAlarmZone(zoneIx);
        if (z.enrolled) {
          publishHADiscoveryZone(zoneIx);
        }
        haDiscoveryStep++;
      } else {
        haDiscoveryInProgress = false;
        haDiscoveryStep = 0;
        haDiscoveryPublished = true;
        lastHADiscovery = millis();
        addLog(F("HA Auto-Discovery published (staggered)"));
        staggeredZoneIndex = 1;
        staggeredZoneActive = true;
      }
    }
  }

  loopMQTT();

  handleAutoEventLog(millis());
  publishTroublesIfChanged(millis());
}

// ============================================================================
// OS-specific functions required by pmax library
// ============================================================================

int log_console_setlogmask(int mask) {
  int oldmask = telnetDbgLevel;
  if (mask == 0) return oldmask;
  telnetDbgLevel = mask;
  return oldmask;
}

void os_debugLog_P(int priority, bool raw, PGM_P format, ...) {
  if (priority <= telnetDbgLevel) {
#ifdef PM_ENABLE_TELNET_ACCESS
    if (!telnetClient.connected()) return;
    va_list ap;
    va_start(ap, format);
    int n = vsnprintf_P(g_dbgBuf, sizeof(g_dbgBuf), format, ap);
    va_end(ap);
    if (n > 0) {
      size_t len = (size_t)n < sizeof(g_dbgBuf) ? (size_t)n : sizeof(g_dbgBuf) - 1;
      telnetClient.write((const uint8_t*)g_dbgBuf, len);
      if (raw == false) {
        telnetClient.write((const uint8_t*)"\r\n", 2);
      }
    }
    yield();
#else
    (void)raw;
    (void)format;
#endif
  }
}

void os_debugLog(int priority, bool raw, const char* function, int line, const char* format, ...) {
  (void)function;
  (void)line;
  if (priority <= telnetDbgLevel) {
#ifdef PM_ENABLE_TELNET_ACCESS
    if (!telnetClient.connected()) return;
    va_list ap;
    va_start(ap, format);
    int n = vsnprintf(g_dbgBuf, sizeof(g_dbgBuf), format, ap);
    va_end(ap);
    if (n > 0) {
      size_t len = (size_t)n < sizeof(g_dbgBuf) ? (size_t)n : sizeof(g_dbgBuf) - 1;
      telnetClient.write((const uint8_t*)g_dbgBuf, len);
      if (raw == false) {
        telnetClient.write((const uint8_t*)"\r\n", 2);
      }
    }
    yield();
#else
    (void)raw;
    (void)format;
#endif
  }
}

void os_usleep(int microseconds) {
  delay(microseconds / 1000);
}

unsigned long os_getCurrentTimeSec() {
  static unsigned int wrapCnt = 0;
  static unsigned long lastVal = 0;
  unsigned long currentVal = millis();

  if (currentVal < lastVal) {
    wrapCnt++;
  }

  lastVal = currentVal;
  unsigned long seconds = currentVal / 1000;
  return (wrapCnt * 4294967UL) + seconds;
}

// Kept 100% identical to original (10 x 5ms = 50ms)
int os_pmComPortRead(void* readBuff, int bytesToRead) {
  int dwTotalRead = 0;
  while (bytesToRead > 0) {
    for (int ix = 0; ix < 10; ix++) {
      if (Serial.available()) {
        break;
      }
      delay(5);
    }

    if (Serial.available() == false) {
      break;
    }

    *((char*)readBuff) = Serial.read();
    dwTotalRead++;
    readBuff = ((char*)readBuff) + 1;
    bytesToRead--;
  }

  return dwTotalRead;
}

int os_pmComPortWrite(const void* dataToWrite, int bytesToWrite) {
  Serial.write((const uint8_t*)dataToWrite, bytesToWrite);
  return bytesToWrite;
}

bool os_pmComPortClose() {
  return true;
}

bool os_pmComPortInit(const char* portName) {
  (void)portName;
  return true;
}

void os_strncat_s(char* dst, int dst_size, const char* src) {
  if (dst == nullptr || src == nullptr || dst_size <= 0) return;
  size_t len = strnlen(dst, (size_t)dst_size);
  if (len >= (size_t)(dst_size - 1)) return;
  strncat(dst, src, (size_t)dst_size - len - 1);
}

int os_cfg_getPacketTimeout() {
  return PACKET_TIMEOUT_DEFINED;
}

static bool inManualTimeSync = false;

static void setPanelTime() {
  unsigned char year, month, day, hour, minutes, seconds;
  inManualTimeSync = true;
  bool ok = os_getLocalTime(year, month, day, hour, minutes, seconds);
  inManualTimeSync = false;
  if (ok) {
    pm.setDateTime(year, month, day, hour, minutes, seconds);
    char buf[72];
    snprintf_P(buf, sizeof(buf), PSTR("Panel clock synced via NTP: %02u/%02u/20%02u %02u:%02u:%02u"),
               (unsigned)day, (unsigned)month, (unsigned)year,
               (unsigned)hour, (unsigned)minutes, (unsigned)seconds);
    addLog(buf);
  } else {
    addLog(F("Panel clock sync skipped: NTP not synced yet"));
  }
}

bool os_getLocalTime(unsigned char& year, unsigned char& month, unsigned char& day,
                     unsigned char& hour, unsigned char& minutes, unsigned char& seconds) {
  time_t nowSec = time(nullptr);
  if (nowSec < 1000000L) return false;

  struct tm ti;
  localtime_r(&nowSec, &ti);

  year = (unsigned char)((ti.tm_year + 1900) % 100);
  month = (unsigned char)(ti.tm_mon + 1);
  day = (unsigned char)ti.tm_mday;
  hour = (unsigned char)ti.tm_hour;
  minutes = (unsigned char)ti.tm_min;
  seconds = (unsigned char)ti.tm_sec;

  if (!inManualTimeSync) {
    char buf[76];
    snprintf_P(buf, sizeof(buf), PSTR("Panel clock auto-synced via NTP: %02u/%02u/20%02u %02u:%02u:%02u"),
               (unsigned)day, (unsigned)month, (unsigned)year,
               (unsigned)hour, (unsigned)minutes, (unsigned)seconds);
    addLog(buf);
  }
  return true;
}

static boolean loopMQTT() {
  unsigned long currentMillis = millis();

  if (!isMqttConfigured()) return false;

  // MQTT reconnection with exponential backoff
  if (!clientMqtt.connected()) {
    haDiscoveryPublished = false;
    pmConfigWasReady = false;
    troublesPublishedValid = false;
    if (currentMillis - mqttLastReconnectAttempt > mqttReconnectInterval) {
      mqttLastReconnectAttempt = currentMillis;
      if (connectMqtt()) {
        publishAlarmStat();
        publishAlarmFlags();
        staggeredZoneIndex = 1;
        staggeredZoneActive = true;
      }
    }
    return false;
  }

  clientMqtt.loop();

  // HA Auto-Discovery once alarm config is downloaded
  bool pmNowReady = pm.isConfigParsed();
  if (pmNowReady && !pmConfigWasReady) {
    haDiscoveryPublished = false;
    addLog(F("Alarm config ready, triggering HA discovery"));
    pm.sendCommand(Pmax_REQSTATUS);
  }
  pmConfigWasReady = pmNowReady;

  if (pmNowReady) {
    if (ha_discovery_prefix[0] == '\0') {
      haDiscoveryInProgress = false;
      haDiscoveryStep = 0;
    } else if (!haDiscoveryPublished && !haDiscoveryInProgress) {
      haDiscoveryInProgress = true;
      haDiscoveryStep = 1;
      addLog(F("Starting staggered HA discovery..."));
    }
    if (haDiscoveryPublished && (currentMillis - lastHADiscovery > HA_DISCOVERY_INTERVAL)) {
      haDiscoveryInProgress = true;
      haDiscoveryStep = 1;
      haDiscoveryPublished = false;
    }
  }

  // Periodic status publish
  if (currentMillis - prevMqtt > intervalMqtt) {
    prevMqtt = currentMillis;
    publishAlarmStat();
    publishAlarmFlags();
    if (!staggeredZoneActive) {
      staggeredZoneIndex = 1;
      staggeredZoneActive = true;
    }
    DEBUG(LOG_INFO, "MQTT periodic publish");
  }

  // Periodic NTP resync check
  if (currentMillis - lastNtpSync > NTP_SYNC_INTERVAL) {
    lastNtpSync = currentMillis;
    configTime(NTP_TZ_INFO, NTP_SERVER);
    if (isTimeSynced()) {
      addLog("NTP resync OK: " + getFormattedLocalTime());
    } else {
      addLog(F("NTP resync failed"));
    }
  }

  return true;
}
