/*
 * PowerMaxEsp8266 (PlatformIO v2.1.1)
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 * Rebuild & adaptation date: 2026-12-20
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include "app_state.h"

namespace {

// Helper to serialize a JsonDocument into shared static buffer and publish (zero heap/stack bloat)
bool publishJsonDoc(const char* topic, const JsonDocument& doc, bool retained) {
  if (doc.overflowed()) {
    char logBuf[96];
    snprintf_P(logBuf, sizeof(logBuf), PSTR("ERROR -> MQTT JSON doc overflow (%u B) on %s"),
               (unsigned)doc.memoryUsage(), topic);
    addLog(logBuf);
    return false;
  }
  size_t n = serializeJson(doc, g_jsonOutBuf, sizeof(g_jsonOutBuf));
  if (n == 0 || n >= sizeof(g_jsonOutBuf)) {
    char logBuf[96];
    snprintf_P(logBuf, sizeof(logBuf), PSTR("ERROR -> MQTT JSON buffer overflow (%u B) on %s"),
               (unsigned)n, topic);
    addLog(logBuf);
    return false;
  }
  return clientMqtt.publish(topic, g_jsonOutBuf, retained);
}

void addHAOrigin(JsonDocument& doc) {
  JsonObject origin = doc.createNestedObject(F("origin"));
  origin[F("name")] = F("PowerMaxEsp8266-V2");
  origin[F("sw_version")] = FW_VERSION;
  origin[F("support_url")] = F("https://github.com/ayasystems/PowerMaxEsp8266-V2");
}

void addHADeviceBlock(JsonObject device) {
  JsonArray ids = device.createNestedArray(F("identifiers"));
  ids.add(mqtt_client);
  device[F("name")] = F("PowerMax Alarm");
  device[F("manufacturer")] = F("Visonic");
  int ptype = pm.getPanelType();
  if (ptype >= 0) {
    device[F("model")] = pm.GetStrPmaxPanelType(ptype);
  } else {
    device[F("model")] = F("PowerMax");
  }
  device[F("sw_version")] = FW_VERSION;
  IPAddress ip = WiFi.localIP();
  if (ip != INADDR_NONE && ip[0] != 0) {
    char cfgUrl[32];
    snprintf_P(cfgUrl, sizeof(cfgUrl), PSTR("http://%u.%u.%u.%u/"), ip[0], ip[1], ip[2], ip[3]);
    device[F("configuration_url")] = cfgUrl;
  }
}

void addHAAvailability(JsonDocument& doc) {
  doc[F("availability_topic")] = F(MQTT_AVAILABILITY_TOPIC);
  doc[F("payload_available")] = F(MQTT_LWT_ONLINE);
  doc[F("payload_not_available")] = F(MQTT_LWT_OFFLINE);
}

bool containsIgnoreCase_P(const char* haystack, PGM_P needleP) {
  if (!haystack || !needleP) return false;
  size_t nLen = strlen_P(needleP);
  if (nLen == 0) return true;
  for (const char* p = haystack; *p; ++p) {
    if (strncasecmp_P(p, needleP, nLen) == 0) return true;
  }
  return false;
}

} // namespace

void callbackMqtt(char* topic, byte* payload, unsigned int length) {
  char message[51];
  unsigned int maxlength = (length < 50) ? length : 50;
  if (maxlength > 0 && payload != nullptr) {
    memcpy(message, payload, maxlength);
  }
  message[maxlength] = '\0';

  char logBuf[96];
  snprintf_P(logBuf, sizeof(logBuf), PSTR("MQTT: callbackMqtt: %s %s"), topic, message);
  addLog(logBuf);

  if (strcmp_P(topic, PSTR("powermax/command")) == 0) {
    if (strcmp_P(message, PSTR("ARMHOME")) == 0) {
      pm.sendCommand(Pmax_ARMHOME);
      clientMqtt.publish("powermax/command_ack", "{\"command\":\"ARMHOME\",\"status\":\"received\"}", false);
    } else if (strcmp_P(message, PSTR("DISARM")) == 0) {
      pm.sendCommand(Pmax_DISARM);
      clientMqtt.publish("powermax/command_ack", "{\"command\":\"DISARM\",\"status\":\"received\"}", false);
    } else if (strcmp_P(message, PSTR("ARMAWAY")) == 0) {
      pm.sendCommand(Pmax_ARMAWAY);
      clientMqtt.publish("powermax/command_ack", "{\"command\":\"ARMAWAY\",\"status\":\"received\"}", false);
    } else if (strcmp_P(message, PSTR("REBOOT")) == 0) {
      clientMqtt.publish("powermax/command_ack", "{\"command\":\"REBOOT\",\"status\":\"received\"}", false);
      clientMqtt.publish(MQTT_AVAILABILITY_TOPIC, MQTT_LWT_OFFLINE, true);
      delay(200);
      ESP.restart();
    } else if (strcmp_P(message, PSTR("STATUS")) == 0) {
      publishAlarmStat();
      publishAlarmFlags();
      staggeredZoneIndex = 1;
      staggeredZoneActive = true;
      clientMqtt.publish("powermax/command_ack", "{\"command\":\"STATUS\",\"status\":\"received\"}", false);
    } else {
      snprintf_P(logBuf, sizeof(logBuf), PSTR("MQTT: Unknown command: %s"), message);
      addLog(logBuf);
    }
  } else if (ha_discovery_prefix[0] != '\0') {
    char birthTopic[48];
    snprintf_P(birthTopic, sizeof(birthTopic), PSTR("%s/status"), ha_discovery_prefix);
    if (strcmp(topic, birthTopic) == 0 && strcmp_P(message, PSTR("online")) == 0) {
      addLog(F("MQTT: HA birth (online) -> re-publishing discovery & states"));
      haDiscoveryPublished = false;
      // Retained "online" arrives right after connect: only start discovery once the
      // panel EEPROM is parsed; otherwise the pmNowReady flow in main.cpp triggers it.
      if (pm.isConfigParsed()) {
        haDiscoveryInProgress = true;
        haDiscoveryStep = 1;
        deferredPublishStatFlags = true;
        deferredPublishAllZones = true;
      }
    }
  }
}

bool isMqttConfigured() {
  return (strcmp_P(mqtt_server, PSTR("none")) != 0 && mqtt_server[0] != '\0');
}

bool isMqttConnected() {
  return isMqttConfigured() && clientMqtt.connected();
}

void setupMqtt() {
  if (!isMqttConfigured()) return;
  wifiClientMQTT.setTimeout(MQTT_TCP_TIMEOUT_MS);
  clientMqtt.setServer(mqtt_server, atoi(mqtt_port));
  clientMqtt.setBufferSize(MQTT_PACKET_BUFFER_SIZE);
  clientMqtt.setKeepAlive(60); // 60s keepalive: discovery can publish many messages
  clientMqtt.setCallback(callbackMqtt);
}

bool connectMqtt() {
  if (!isMqttConfigured()) return false;

  bool connected = false;
  if (mqtt_user[0] != '\0') {
    connected = clientMqtt.connect(mqtt_client, mqtt_user, mqtt_pass,
                                   MQTT_AVAILABILITY_TOPIC, 1, true, MQTT_LWT_OFFLINE);
  } else {
    connected = clientMqtt.connect(mqtt_client,
                                   MQTT_AVAILABILITY_TOPIC, 1, true, MQTT_LWT_OFFLINE);
  }

  char logBuf[96];
  if (connected) {
    snprintf_P(logBuf, sizeof(logBuf), PSTR("MQTT connected to %s"), mqtt_server);
    addLog(logBuf);
    clientMqtt.subscribe("powermax/command");
    if (ha_discovery_prefix[0] != '\0') {
      char birthTopic[48];
      snprintf_P(birthTopic, sizeof(birthTopic), PSTR("%s/status"), ha_discovery_prefix);
      clientMqtt.subscribe(birthTopic);
    }
    clientMqtt.publish(MQTT_AVAILABILITY_TOPIC, MQTT_LWT_ONLINE, true);
    mqttReconnectInterval = MQTT_RECONNECT_INITIAL_INTERVAL;
    mqttLastReconnectAttempt = 0;
    return true;
  } else {
    snprintf_P(logBuf, sizeof(logBuf), PSTR("MQTT connection failed, rc=%d"), clientMqtt.state());
    addLog(logBuf);
    mqttReconnectInterval = min(mqttReconnectInterval * 2, MQTT_RECONNECT_MAX_INTERVAL);
    return false;
  }
}

void publishAlarmStat() {
  if (!isMqttConnected()) return;

  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  SystemStatus stat = pm.getStat();
  int panelType = pm.getPanelType();
  int modelType = pm.getModelType();
  int alarmState = pm.getAlarmState();

  char numBuf[12];
  doc[F("client")] = mqtt_client;
  snprintf_P(numBuf, sizeof(numBuf), PSTR("%d"), (int)stat);
  doc[F("stat")] = numBuf;
  doc[F("stat_str")] = pm.GetStrPmaxSystemStatus(stat);
  doc[F("lastCom")] = (int)pm.getSecondsFromLastComm();
  snprintf_P(numBuf, sizeof(numBuf), PSTR("%d"), panelType);
  doc[F("panelType")] = numBuf;
  doc[F("panelTypeStr")] = pm.GetStrPmaxPanelType(panelType);
  snprintf_P(numBuf, sizeof(numBuf), PSTR("%d"), modelType);
  doc[F("panelModelType")] = numBuf;
  snprintf_P(numBuf, sizeof(numBuf), PSTR("%d"), alarmState);
  doc[F("alarmState")] = numBuf;
  doc[F("alarmStateStr")] = pm.GetStrPmaxLogEvents(alarmState);
  uint32_t freeHeap = ESP.getFreeHeap();
  uint8_t heapFreePct = (heapBoot > 0) ? (uint8_t)min(100UL, (unsigned long)((freeHeap * 100UL) / heapBoot)) : 0;
  int rssi = WiFi.RSSI();
  int wifiSignalPct = constrain(2 * (rssi + 100), 0, 100);
  doc[F("uptime")] = (unsigned long)(millis() / 1000);
  doc[F("freeHeap")] = freeHeap;
  doc[F("heapFreePct")] = heapFreePct;
  doc[F("heapFrag")] = ESP.getHeapFragmentation();
  doc[F("wifiRSSI")] = rssi;
  doc[F("wifiSignalPct")] = wifiSignalPct;
  doc[F("resetReason")] = ESP.getResetReason();

  publishJsonDoc("powermax/stat", doc, mqtt_retain);
  DEBUG(LOG_INFO, "powermax/stat");

  // Also publish the simple HA-compatible alarm state
  publishAlarmStateHA();
}

void publishAlarmFlags() {
  if (!isMqttConnected()) return;

  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  unsigned char flags = pm.getAlarmFlags();
  char numBuf[8];
  snprintf_P(numBuf, sizeof(numBuf), PSTR("%d"), (int)flags);

  doc[F("client")] = mqtt_client;
  doc[F("flags")] = numBuf;
  doc[F("flags_ready")] = pm.isFlagSet(0);
  doc[F("flags_alertInMemory")] = pm.isFlagSet(1);
  doc[F("flags_trouble")] = pm.isFlagSet(2);
  doc[F("flags_bypasOn")] = pm.isFlagSet(3);
  doc[F("flags_last10sec")] = pm.isFlagSet(4);
  doc[F("flags_zoneEvent")] = pm.isFlagSet(5);
  doc[F("flags_armDisarmEvent")] = pm.isFlagSet(6);
  doc[F("flags_alarmEvent")] = pm.isFlagSet(7);
  doc[F("FreeHeap")] = ESP.getFreeHeap();

  publishJsonDoc("powermax/flags", doc, mqtt_retain);
  DEBUG(LOG_INFO, "powermax/flags");
}

void publishAlarmZones() {
  for (int ix = 1; ix < MAX_ZONE_COUNT; ix++) {
    const Zone& z = pm.getAlarmZone(ix);
    if (z.enrolled) {
      publishAlarmZone(ix);
      clientMqtt.loop();
      yield();
    }
  }
}

void publishAlarmZone(unsigned char ix) {
  publishAlarmZone((int)ix);
}

void publishAlarmZone(int ix) {
  if (!isMqttConnected()) return;

  unsigned long currentTime = os_getCurrentTimeSec();
  const Zone& alarmZone = pm.getAlarmZone(ix);

  if (alarmZone.enrolled) {
    g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;

    doc[F("client")] = mqtt_client;
    doc[F("zoneId")] = ix;
    // v2.1.3: nombre de zona decodificado a UTF-8 (issue #1)
    // doc[F("zoneName")] = alarmZone.name;
    char zoneNameUtf8[ZONE_NAME_UTF8_SIZE];
    decodeZoneName(alarmZone.name, zoneNameUtf8, sizeof(zoneNameUtf8));
    doc[F("zoneName")] = zoneNameUtf8;
    doc[F("zoneType")] = alarmZone.zoneType;
    doc[F("zoneTypeStr")] = alarmZone.zoneTypeStr;
    doc[F("sensorId")] = alarmZone.sensorId;
    doc[F("sensorType")] = alarmZone.sensorType;
    doc[F("sensorMake")] = alarmZone.sensorMake;
    doc[F("device_class")] = getHADeviceClass(alarmZone);
    doc[F("enrolled")] = alarmZone.enrolled;
    doc[F("signalStrength")] = alarmZone.signalStrength;
    doc[F("lastEvent")] = (int)alarmZone.lastEvent;
    doc[F("lastEventStr")] = pm.GetStrPmaxZoneEventTypes(alarmZone.lastEvent);
    doc[F("lastEventTime")] = alarmZone.lastEventTime;
    doc[F("lastEventTimeAgo")] = currentTime - alarmZone.lastEventTime;
    doc[F("stat_doorOpen")] = alarmZone.stat.doorOpen;
    doc[F("stat_bypased")] = alarmZone.stat.bypased;
    doc[F("stat_lowBattery")] = alarmZone.stat.lowBattery;
    doc[F("stat_active")] = alarmZone.stat.active;
    doc[F("stat_tamper")] = alarmZone.stat.tamper;
    // Flat boolean for Domoticz-compatible discovery (open contact or motion in the last 120 s)
    doc[F("ha_active")] = (bool)(alarmZone.stat.doorOpen ||
                                 (alarmZone.lastEvent == 5 && (currentTime - alarmZone.lastEventTime) <= 120));
    // Native per-zone battery level (0 = low battery, 90 = OK) for Domoticz BatteryLevel
    doc[F("battery")] = alarmZone.stat.lowBattery ? 0 : 90;

    if (doc.overflowed()) {
      addLog(F("ERROR -> MQTT JSON doc overflow on powermax/zone"));
      return;
    }
    size_t n = serializeJson(doc, g_jsonOutBuf, sizeof(g_jsonOutBuf));
    if (n > 0 && n < sizeof(g_jsonOutBuf)) {
      if (!clientMqtt.publish("powermax/zone", g_jsonOutBuf, mqtt_retain)) {
        addLog(F("ERROR -> Publish powermax/zone"));
      }
      char specificTopic[32];
      snprintf_P(specificTopic, sizeof(specificTopic), PSTR("powermax/zone%d"), ix);
      clientMqtt.publish(specificTopic, g_jsonOutBuf, mqtt_retain);
    }
    DEBUG(LOG_INFO, "powermax/zone");
  }
}

void publishSytemDisarmed(unsigned char whoDisarmed, const char* whoDisarmedStr) {
  if (!isMqttConnected()) return;
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  doc[F("client")] = mqtt_client;
  doc[F("event")] = F("DISARMED");
  doc[F("whoDisarmed")] = whoDisarmed;
  doc[F("whoDisarmedStr")] = whoDisarmedStr;
  size_t n = serializeJson(doc, g_jsonOutBuf, sizeof(g_jsonOutBuf));
  if (n > 0 && n < sizeof(g_jsonOutBuf)) {
    char logBuf[96];
    snprintf_P(logBuf, sizeof(logBuf), PSTR("DISARMED: %.80s"), g_jsonOutBuf);
    addLog(logBuf);
    if (!clientMqtt.publish("powermax/system", g_jsonOutBuf, mqtt_retain)) {
      addLog(F("ERROR -> Publish powermax/system"));
    }
  }
}

void publishSytemArmed(unsigned char whoArmed, const char* whoArmedStr, unsigned char armType, const char* armTypeStr) {
  if (!isMqttConnected()) return;
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  doc[F("client")] = mqtt_client;
  doc[F("event")] = F("ARMED");
  doc[F("whoArmed")] = whoArmed;
  doc[F("whoArmedStr")] = whoArmedStr;
  doc[F("armType")] = armType;
  doc[F("armTypeStr")] = armTypeStr;
  size_t n = serializeJson(doc, g_jsonOutBuf, sizeof(g_jsonOutBuf));
  if (n > 0 && n < sizeof(g_jsonOutBuf)) {
    char logBuf[96];
    snprintf_P(logBuf, sizeof(logBuf), PSTR("ARMED: %.84s"), g_jsonOutBuf);
    addLog(logBuf);
    if (!clientMqtt.publish("powermax/system", g_jsonOutBuf, mqtt_retain)) {
      addLog(F("ERROR -> Publish powermax/system"));
    }
  }
}

void publishAlarmStarted(unsigned char alarmType, const char* alarmTypeStr, unsigned char zoneTripped, const char* zoneTrippedStr) {
  if (!isMqttConnected()) return;
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  doc[F("client")] = mqtt_client;
  doc[F("event")] = F("ALARMSTARTED");
  doc[F("alarmType")] = alarmType;
  doc[F("alarmTypeStr")] = alarmTypeStr;
  doc[F("zoneTripped")] = zoneTripped;
  doc[F("zoneTrippedStr")] = zoneTrippedStr;
  size_t n = serializeJson(doc, g_jsonOutBuf, sizeof(g_jsonOutBuf));
  if (n > 0 && n < sizeof(g_jsonOutBuf)) {
    char logBuf[96];
    snprintf_P(logBuf, sizeof(logBuf), PSTR("ALARMSTARTED: %.78s"), g_jsonOutBuf);
    addLog(logBuf);
    if (!clientMqtt.publish("powermax/system", g_jsonOutBuf, mqtt_retain)) {
      addLog(F("ERROR -> Publish powermax/system"));
    }
  }
}

void publishAlarmCancelled(unsigned char whoDisarmed, const char* whoDisarmedStr) {
  if (!isMqttConnected()) return;
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  doc[F("client")] = mqtt_client;
  doc[F("event")] = F("ALARMCANCELLED");
  doc[F("whoDisarmed")] = whoDisarmed;
  doc[F("whoDisarmedStr")] = whoDisarmedStr;
  size_t n = serializeJson(doc, g_jsonOutBuf, sizeof(g_jsonOutBuf));
  if (n > 0 && n < sizeof(g_jsonOutBuf)) {
    char logBuf[96];
    snprintf_P(logBuf, sizeof(logBuf), PSTR("ALARMCANCELLED: %.76s"), g_jsonOutBuf);
    addLog(logBuf);
    if (!clientMqtt.publish("powermax/system", g_jsonOutBuf, mqtt_retain)) {
      addLog(F("ERROR -> Publish powermax/system"));
    }
  }
}

// ============================================================================
// Home Assistant MQTT Auto-Discovery
// ============================================================================

const char* getHAAlarmState() {
  SystemStatus stat = pm.getStat();
  if (pm.isFlagSet(7)) return "triggered";

  switch (stat) {
    case SS_Disarm:      return "disarmed";
    case SS_Exit_Delay:  return "arming";
    case SS_Exit_Delay2: return "arming";
    case SS_Entry_Delay: return "pending";
    case SS_Armed_Home:  return "armed_home";
    case SS_Armed_Away:  return "armed_away";
    case SS_Home_Bypass: return "armed_home";
    case SS_Away_Bypass: return "armed_away";
    case SS_Ready:       return "disarmed";
    case SS_Not_Ready:   return "disarmed";
    case SS_User_Test:   return "disarmed";
    case SS_Downloading: return "disarmed";
    case SS_Programming: return "disarmed";
    case SS_Installer:   return "disarmed";
    default:             return "disarmed";
  }
}

void publishAlarmStateHA() {
  if (!isMqttConnected()) return;
  clientMqtt.publish(HA_ALARM_STATE_TOPIC, getHAAlarmState(), true);
  if (ha_domoticz_compat) {
    // Plain-text state matching the Domoticz select options
    const char* st = getHAAlarmState();
    const char* mode = "DISARM";
    if (strcmp_P(st, PSTR("armed_home")) == 0) mode = "ARMHOME";
    else if (strcmp_P(st, PSTR("armed_away")) == 0) mode = "ARMAWAY";
    clientMqtt.publish("powermax/alarm_mode", mode, true);
  }
}

const char* getHADeviceClass(const Zone& z) {
  if (z.sensorType != nullptr) {
    if (strcmp_P(z.sensorType, PSTR("Motion")) == 0)    return "motion";
    if (strcmp_P(z.sensorType, PSTR("Smoke")) == 0)     return "smoke";
    if (strcmp_P(z.sensorType, PSTR("Flood")) == 0)     return "moisture";
    if (strcmp_P(z.sensorType, PSTR("Gas")) == 0)       return "gas";
    if (strcmp_P(z.sensorType, PSTR("Vibration")) == 0 ||
        strcmp_P(z.sensorType, PSTR("Shock")) == 0)     return "vibration";
    if (strcmp_P(z.sensorType, PSTR("Magnet")) == 0) {
      if (ha_domoticz_compat) return "door"; // Domoticz maps only door/motion
      // v2.1.3: detección de ventana sobre el nombre decodificado, con palabras nórdicas y alemana
      // if (containsIgnoreCase_P(z.name, PSTR("window")) ||
      //     containsIgnoreCase_P(z.name, PSTR("ventana"))) {
      char decodedName[ZONE_NAME_UTF8_SIZE];
      decodeZoneName(z.name, decodedName, sizeof(decodedName));
      if (containsIgnoreCase_P(decodedName, PSTR("window")) ||
          containsIgnoreCase_P(decodedName, PSTR("ventana")) ||
          containsIgnoreCase_P(decodedName, PSTR("fönster")) ||
          containsIgnoreCase_P(decodedName, PSTR("vindue")) ||
          containsIgnoreCase_P(decodedName, PSTR("vindu")) ||
          containsIgnoreCase_P(decodedName, PSTR("fenster"))) {
        return "window";
      }
      return "door";
    }
  }
  return "door";
}

void publishHADiscoveryAlarmPanel() {
  if (!isMqttConnected()) return;

  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  char uid[64];
  char topic[96];
  snprintf_P(uid, sizeof(uid), PSTR("%s_alarm"), mqtt_client);
  snprintf_P(topic, sizeof(topic), PSTR("%s/alarm_control_panel/%s/alarm/config"), ha_discovery_prefix, mqtt_client);

  // HA has_entity_name convention: null name uses the device name ("PowerMax Alarm")
  if (ha_domoticz_compat) {
    doc[F("name")] = F("PowerMax Alarm");
    doc[F("object_id")] = F("powermax_alarm");
  } else {
    doc[F("name")] = (const char*)nullptr;
  }
  doc[F("unique_id")] = uid;
  doc[F("default_entity_id")] = F("alarm_control_panel.powermax_alarm");
  doc[F("state_topic")] = F(HA_ALARM_STATE_TOPIC);
  doc[F("command_topic")] = F("powermax/command");
  doc[F("payload_arm_home")] = F("ARMHOME");
  doc[F("payload_arm_away")] = F("ARMAWAY");
  doc[F("payload_disarm")] = F("DISARM");
  JsonArray sf = doc.createNestedArray(F("supported_features"));
  sf.add(F("arm_home"));
  sf.add(F("arm_away"));
  bool hasCode = (ha_code[0] != '\0');
  if (hasCode) {
    doc[F("code")] = ha_code;
  }
  doc[F("code_arm_required")] = hasCode;
  doc[F("code_disarm_required")] = hasCode;
  addHAAvailability(doc);
  addHAOrigin(doc);
  addHADeviceBlock(doc.createNestedObject(F("device")));

  if (!publishJsonDoc(topic, doc, true)) {
    addLog(F("HA discovery FAILED: alarm panel (buffer too small?)"));
  }
  clientMqtt.loop();
  publishHADiscoveryModeSelect();
}

// Domoticz compatibility: "select" entity -> Domoticz Selector Switch.
// When the mode is off, clear the retained config so the entity disappears.
void publishHADiscoveryModeSelect() {
  if (!isMqttConnected()) return;
  char topic[96];
  snprintf_P(topic, sizeof(topic), PSTR("%s/select/%s/mode/config"), ha_discovery_prefix, mqtt_client);
  if (!ha_domoticz_compat) {
    clientMqtt.publish(topic, "", true);
    return;
  }
  char uid[64];
  snprintf_P(uid, sizeof(uid), PSTR("%s_mode"), mqtt_client);
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;
  doc[F("name")] = F("PowerMax Mode");
  doc[F("unique_id")] = uid;
  doc[F("object_id")] = F("powermax_mode");
  doc[F("default_entity_id")] = F("select.powermax_mode");
  doc[F("state_topic")] = F("powermax/alarm_mode");
  doc[F("command_topic")] = F("powermax/command");
  JsonArray opts = doc.createNestedArray(F("options"));
  opts.add(F("DISARM"));
  opts.add(F("ARMHOME"));
  opts.add(F("ARMAWAY"));
  doc[F("icon")] = F("mdi:shield-home");
  addHAAvailability(doc);
  addHAOrigin(doc);
  addHADeviceBlock(doc.createNestedObject(F("device")));
  if (!publishJsonDoc(topic, doc, true)) {
    addLog(F("HA discovery FAILED: mode select (buffer too small?)"));
  }
}

__attribute__((noinline)) static void publishHADiagEntity(
    const char* component,
    const char* idSuffix,
    const __FlashStringHelper* name,
    const __FlashStringHelper* defaultEntityId,
    const __FlashStringHelper* stateTopic,
    const __FlashStringHelper* valueTemplate,
    const __FlashStringHelper* unit,
    const __FlashStringHelper* devClass,
    const __FlashStringHelper* stateClass,
    const __FlashStringHelper* icon,
    bool isBinary,
    bool isDiag,
    int enabledDefault) {
  char uid[64];
  char topic[96];
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;

  snprintf_P(uid, sizeof(uid), PSTR("%s_%s"), mqtt_client, idSuffix);
  snprintf_P(topic, sizeof(topic), PSTR("%s/%s/%s/%s/config"), ha_discovery_prefix, component, mqtt_client, idSuffix);

  doc[F("name")] = name;
  doc[F("unique_id")] = uid;
  doc[F("default_entity_id")] = defaultEntityId;
  if (ha_domoticz_compat) {
    const char* de = (const char*)defaultEntityId;
    char oid[48];
    strncpy_P(oid, de, sizeof(oid) - 1);
    oid[sizeof(oid) - 1] = '\0';
    char* dot = strchr(oid, '.');
    doc[F("object_id")] = dot ? dot + 1 : oid;
  }
  doc[F("state_topic")] = stateTopic;
  bool flatBool = ha_domoticz_compat && isBinary && strcmp_P(idSuffix, PSTR("trouble")) == 0;
  if (flatBool) {
    doc[F("value_template")] = F("{{ value_json.flags_trouble }}");
    doc[F("payload_on")] = F("true");
    doc[F("payload_off")] = F("false");
  } else {
    doc[F("value_template")] = valueTemplate;
    if (isBinary) {
      doc[F("payload_on")] = F("ON");
      doc[F("payload_off")] = F("OFF");
    }
  }
  if (unit) doc[F("unit_of_measurement")] = unit;
  if (devClass) doc[F("device_class")] = devClass;
  if (stateClass) doc[F("state_class")] = stateClass;
  if (icon) doc[F("icon")] = icon;
  if (isDiag) doc[F("entity_category")] = F("diagnostic");
  if (enabledDefault == 0) doc[F("enabled_by_default")] = false;
  else if (enabledDefault == 1) doc[F("enabled_by_default")] = true;
  addHAAvailability(doc);
  addHAOrigin(doc);
  addHADeviceBlock(doc.createNestedObject(F("device")));
  publishJsonDoc(topic, doc, true);
}

void publishHADiscoveryDiagnostics() {
  if (!isMqttConnected()) return;

  char clearTopic[96];
  if (ha_domoticz_compat) {
    // Domoticz ignores dBm sensors and misinterprets keys containing "RSSI": publish 0-100% Wi-Fi Signal instead
    snprintf_P(clearTopic, sizeof(clearTopic), PSTR("%s/sensor/%s/wifi_rssi/config"), ha_discovery_prefix, mqtt_client);
    clientMqtt.publish(clearTopic, "", true);
    publishHADiagEntity("sensor", "wifi_signal", F("Wi-Fi Signal"), F("sensor.powermax_wifi_signal"),
                        F("powermax/stat"), F("{{ value_json.wifiSignalPct }}"), F("%"),
                        nullptr, F("measurement"), F("mdi:wifi"), false, true, -1);
  } else {
    snprintf_P(clearTopic, sizeof(clearTopic), PSTR("%s/sensor/%s/wifi_signal/config"), ha_discovery_prefix, mqtt_client);
    clientMqtt.publish(clearTopic, "", true);
    publishHADiagEntity("sensor", "wifi_rssi", F("WiFi Signal"), F("sensor.powermax_wifi_rssi"),
                        F("powermax/stat"), F("{{ value_json.wifiRSSI }}"), F("dBm"),
                        F("signal_strength"), F("measurement"), nullptr, false, true, 0);
  }
  clientMqtt.loop();
  publishHADiagEntity("sensor", "heap_free_pct", F("Free Heap"), F("sensor.powermax_heap_free_pct"),
                      F("powermax/stat"), F("{{ value_json.heapFreePct }}"), F("%"),
                      nullptr, F("measurement"), F("mdi:memory"), false, true, -1);
  clientMqtt.loop();
  publishHADiagEntity("sensor", "heap_frag", F("Heap Fragmentation"), F("sensor.powermax_heap_frag"),
                      F("powermax/stat"), F("{{ value_json.heapFrag }}"), F("%"),
                      nullptr, F("measurement"), F("mdi:chart-pie"), false, true, -1);
  clientMqtt.loop();
  publishHADiagEntity("sensor", "reset_reason", F("Reset Reason"), F("sensor.powermax_reset_reason"),
                      F("powermax/stat"), F("{{ value_json.resetReason }}"), nullptr,
                      nullptr, nullptr, F("mdi:restart"), false, true, -1);
  clientMqtt.loop();
  publishHADiagEntity("sensor", "uptime", F("Uptime"), F("sensor.powermax_uptime"),
                      F("powermax/stat"), F("{{ value_json.uptime }}"), F("s"),
                      F("duration"), nullptr, nullptr, false, true, 0);
  clientMqtt.loop();
  publishHADiagEntity("sensor", "lastcom", F("Last Comm"), F("sensor.powermax_last_comm"),
                      F("powermax/stat"), F("{{ value_json.lastCom }}"), F("s"),
                      F("duration"), nullptr, nullptr, false, true, 0);
  clientMqtt.loop();
  publishHADiagEntity("binary_sensor", "trouble", F("Trouble"), F("binary_sensor.powermax_trouble"),
                      F("powermax/flags"), F("{{ 'ON' if value_json.flags_trouble else 'OFF' }}"), nullptr,
                      F("problem"), nullptr, nullptr, true, true, -1);
  clientMqtt.loop();
  publishHADiagEntity("binary_sensor", "not_ready", F("Not Ready"), F("binary_sensor.powermax_not_ready"),
                      F("powermax/stat"), F("{{ 'ON' if value_json.stat_str == 'Not Ready' else 'OFF' }}"), nullptr,
                      F("problem"), nullptr, nullptr, true, false, -1);
  clientMqtt.loop();
  publishHADiagEntity("sensor", "panel_status", F("Status"), F("sensor.powermax_panel_status"),
                      F("powermax/stat"), F("{{ value_json.stat_str }}"), nullptr,
                      nullptr, nullptr, F("mdi:shield-home"), false, false, -1);
}

__attribute__((noinline)) static void publishHAZoneBinary(
    int ix,
    const char* zoneTopic,
    const char* name,
    const char* idSuffix,
    const char* objSuffix,
    const __FlashStringHelper* valueTemplate,
    const char* devClass,
    bool isDiag) {
  char uid[64];
  char defEntId[56];
  char topic[104];
  g_jsonDoc.clear();
  JsonDocument& doc = g_jsonDoc;

  snprintf_P(uid, sizeof(uid), PSTR("%s_zone%d_%s"), mqtt_client, ix, idSuffix);
  if (objSuffix[0] != '\0') {
    snprintf_P(defEntId, sizeof(defEntId), PSTR("binary_sensor.powermax_zone%d_%s"), ix, objSuffix);
  } else {
    snprintf_P(defEntId, sizeof(defEntId), PSTR("binary_sensor.powermax_zone%d"), ix);
  }
  snprintf_P(topic, sizeof(topic), PSTR("%s/binary_sensor/%s/zone%d_%s/config"), ha_discovery_prefix, mqtt_client, ix, idSuffix);

  doc[F("name")] = name;
  doc[F("unique_id")] = uid;
  doc[F("default_entity_id")] = defEntId;
  if (ha_domoticz_compat) {
    const char* dot = strchr(defEntId, '.');
    doc[F("object_id")] = dot ? dot + 1 : defEntId;
  }
  doc[F("state_topic")] = zoneTopic;
  if (ha_domoticz_compat) {
    // Flat templates + true/false payloads for Domoticz GetValueFromTemplate
    if (strcmp_P(idSuffix, PSTR("battery")) == 0)      doc[F("value_template")] = F("{{ value_json.stat_lowBattery }}");
    else if (strcmp_P(idSuffix, PSTR("tamper")) == 0)  doc[F("value_template")] = F("{{ value_json.stat_tamper }}");
    else                                               doc[F("value_template")] = F("{{ value_json.ha_active }}");
    doc[F("payload_on")] = F("true");
    doc[F("payload_off")] = F("false");
  } else {
    doc[F("value_template")] = valueTemplate;
    doc[F("payload_on")] = F("ON");
    doc[F("payload_off")] = F("OFF");
  }
  doc[F("device_class")] = devClass;
  if (isDiag) {
    doc[F("entity_category")] = F("diagnostic");
    doc[F("enabled_by_default")] = true;
  }
  addHAAvailability(doc);
  addHAOrigin(doc);
  addHADeviceBlock(doc.createNestedObject(F("device")));
  publishJsonDoc(topic, doc, true);
}

void publishHADiscoveryZone(int ix) {
  if (!isMqttConnected()) return;

  const Zone& alarmZone = pm.getAlarmZone(ix);
  if (!alarmZone.enrolled) return;

  char zoneTopic[28];
  char zoneName[40];
  char nameBuf[48];

  snprintf_P(zoneTopic, sizeof(zoneTopic), PSTR("powermax/zone%d"), ix);
  if (alarmZone.name && alarmZone.name[0] != '\0') {
    // v2.1.3: nombre visible de discovery decodificado a UTF-8; ids y topics siguen basados en el número de zona
    // strlcpy(zoneName, alarmZone.name, sizeof(zoneName));
    decodeZoneName(alarmZone.name, zoneName, sizeof(zoneName));
    if (zoneName[0] == '\0') snprintf_P(zoneName, sizeof(zoneName), PSTR("Zone %d"), ix);
  } else {
    snprintf_P(zoneName, sizeof(zoneName), PSTR("Zone %d"), ix);
  }

  publishHAZoneBinary(ix, zoneTopic, zoneName, "state", "",
                      F("{{ 'ON' if value_json.stat_doorOpen or (value_json.lastEvent == 5 and value_json.lastEventTimeAgo | int <= 120) else 'OFF' }}"),
                      getHADeviceClass(alarmZone), false);

  if (ha_domoticz_compat) {
    // Domoticz reads native "battery" (0/90) directly from powermax/zoneN; clear any legacy zoneN_battery sensor
    char batTopic[104];
    snprintf_P(batTopic, sizeof(batTopic), PSTR("%s/binary_sensor/%s/zone%d_battery/config"),
               ha_discovery_prefix, mqtt_client, ix);
    clientMqtt.publish(batTopic, "", true);
  } else {
    snprintf_P(nameBuf, sizeof(nameBuf), PSTR("%s Battery"), zoneName);
    publishHAZoneBinary(ix, zoneTopic, nameBuf, "battery", "battery",
                        F("{{ 'ON' if value_json.stat_lowBattery else 'OFF' }}"),
                        "battery", true);
  }

  snprintf_P(nameBuf, sizeof(nameBuf), PSTR("%s Tamper"), zoneName);
  publishHAZoneBinary(ix, zoneTopic, nameBuf, "tamper", "tamper",
                      F("{{ 'ON' if value_json.stat_tamper else 'OFF' }}"),
                      "tamper", true);
}

void publishHADiscovery() {
  if (ha_discovery_prefix[0] == '\0') return; // HA discovery disabled
  if (!isMqttConnected()) return;

  addLog(F("Publishing HA Auto-Discovery..."));

  publishHADiscoveryAlarmPanel();
  clientMqtt.loop();

  publishHADiscoveryDiagnostics();
  clientMqtt.loop();

  for (int ix = 1; ix < MAX_ZONE_COUNT; ix++) {
    const Zone& z = pm.getAlarmZone(ix);
    if (z.enrolled) {
      publishHADiscoveryZone(ix);
      clientMqtt.loop();
      yield();
    }
  }

  haDiscoveryPublished = true;
  lastHADiscovery = millis();
  addLog(F("HA Auto-Discovery published"));
}
