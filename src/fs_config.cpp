/*
 * PowerMaxEsp8266 (PlatformIO v2.1.1)
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 * Rebuild & adaptation date: 2026-12-20
 */

#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>
#include "app_state.h"

#if __has_include("secrets.h")
  #include "secrets.h"
  #define HAS_LOCAL_SECRETS 1
#else
  #define HAS_LOCAL_SECRETS 0
#endif

namespace {

void logSanitizedConfig(const char* prefix) {
  char buf[96];
  snprintf_P(buf, sizeof(buf), PSTR("%s: server=%s:%s user=%s client=%s retain=%s"),
             prefix, mqtt_server, mqtt_port,
             mqtt_user[0] ? mqtt_user : "(none)",
             mqtt_client[0] ? mqtt_client : "(auto)",
             mqtt_retain ? "true" : "false");
  addLog(buf);
}

#if HAS_LOCAL_SECRETS
bool applySecretsDefaultsIfPresent() {
  bool applied = false;
  if (strcmp(mqtt_server, "none") == 0 || mqtt_server[0] == '\0') {
#ifdef SECRET_MQTT_SERVER
    if (strlen(SECRET_MQTT_SERVER) > 0) {
      strlcpy(mqtt_server, SECRET_MQTT_SERVER, sizeof(mqtt_server));
      applied = true;
    }
#endif
#ifdef SECRET_MQTT_PORT
    if (strlen(SECRET_MQTT_PORT) > 0) strlcpy(mqtt_port, SECRET_MQTT_PORT, sizeof(mqtt_port));
#endif
#ifdef SECRET_MQTT_USER
    if (strlen(SECRET_MQTT_USER) > 0) strlcpy(mqtt_user, SECRET_MQTT_USER, sizeof(mqtt_user));
#endif
#ifdef SECRET_MQTT_PASS
    if (strlen(SECRET_MQTT_PASS) > 0) strlcpy(mqtt_pass, SECRET_MQTT_PASS, sizeof(mqtt_pass));
#endif
#ifdef SECRET_MQTT_CLIENT
    if (strlen(SECRET_MQTT_CLIENT) > 0) strlcpy(mqtt_client, SECRET_MQTT_CLIENT, sizeof(mqtt_client));
#endif
#ifdef SECRET_HA_CODE
    if (strlen(SECRET_HA_CODE) > 0) strlcpy(ha_code, SECRET_HA_CODE, sizeof(ha_code));
#endif
  }
  return applied;
}
#endif

void runWiFiPortal(bool onDemand) {
  char retainBuf[6];
  strlcpy(retainBuf, mqtt_retain ? "true" : "false", sizeof(retainBuf));

  WiFiManager wm;
  WiFiManagerParameter p_server("server", "mqtt server", mqtt_server, 40);
  WiFiManagerParameter p_port("port", "mqtt port", mqtt_port, 6);
  WiFiManagerParameter p_user("user", "mqtt user", mqtt_user, 40);
  WiFiManagerParameter p_pass("pass", "mqtt pass", mqtt_pass, 40);
  WiFiManagerParameter p_client("client", "mqtt client", mqtt_client, 40);
  WiFiManagerParameter p_retain("retain", "mqtt retain (true/false)", retainBuf, 6);

  wm.addParameter(&p_server);
  wm.addParameter(&p_port);
  wm.addParameter(&p_user);
  wm.addParameter(&p_pass);
  wm.addParameter(&p_client);
  wm.addParameter(&p_retain);

  wm.setDebugOutput(false);
  wm.setSaveConfigCallback(saveConfigCallback);
  shouldSaveConfig = false;

  if (onDemand) {
    wm.setConfigPortalTimeout(120);
    wm.startConfigPortal("OnDemandAP", "");
  } else {
    wm.setConfigPortalTimeout(WIFI_CONFIG_PORTAL_TIMEOUT);
    wm.autoConnect();
  }

  strlcpy(mqtt_server, p_server.getValue(), sizeof(mqtt_server));
  strlcpy(mqtt_port, p_port.getValue(), sizeof(mqtt_port));
  strlcpy(mqtt_user, p_user.getValue(), sizeof(mqtt_user));
  strlcpy(mqtt_pass, p_pass.getValue(), sizeof(mqtt_pass));
  strlcpy(mqtt_client, p_client.getValue(), sizeof(mqtt_client));
  mqtt_retain = (strcmp(p_retain.getValue(), "true") == 0);
}

} // namespace

bool saveConfigToFS() {
  g_jsonDoc.clear();
  JsonDocument& json = g_jsonDoc;
  json[F("mqtt_server")] = mqtt_server;
  json[F("mqtt_port")] = mqtt_port;
  json[F("mqtt_user")] = mqtt_user;
  json[F("mqtt_pass")] = mqtt_pass;
  json[F("mqtt_client")] = mqtt_client;
  json[F("mqtt_retain")] = mqtt_retain ? F("true") : F("false");
  json[F("ha_code")] = ha_code;
  sanitizeHaPrefix(ha_discovery_prefix);
  json[F("ha_discovery_prefix")] = ha_discovery_prefix;
  json[F("ha_domoticz_compat")] = ha_domoticz_compat;
  json[F("panel_lang")] = zoneTextSettingKey(panel_lang);  // v2.1.3: idioma de la central

  File configFile = LittleFS.open("/config.json", "w");
  if (!configFile) {
    addLog(F("Failed to open /config.json for writing"));
    return false;
  }

  serializeJson(json, configFile);
  configFile.close();
  logSanitizedConfig("SAVE");
  return true;
}

void wifiManagerSetup() {
  WiFi.hostname("powermaxEsp");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

#if HAS_LOCAL_SECRETS && defined(SECRET_WIFI_SSID) && defined(SECRET_WIFI_PASS)
  // Fast STA connect with optional local secrets if credentials are not yet stored
  if (WiFi.SSID().length() == 0 && strlen(SECRET_WIFI_SSID) > 0) {
    addLog(F("Connecting WiFi from local secrets.h..."));
    WiFi.begin(SECRET_WIFI_SSID, SECRET_WIFI_PASS);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - t0) < 15000UL) {
      delay(250);
    }
    if (WiFi.status() == WL_CONNECTED) {
      addLog(F("WiFi connected via secrets.h"));
      return;
    }
  }
#endif

  runWiFiPortal(false);

  if (shouldSaveConfig) {
    saveConfigToFS();
    shouldSaveConfig = false;
  }

  // Force STA mode so next boot does not stay stuck in AP mode
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
}

void startOnDemandConfigPortal() {
  runWiFiPortal(true);

  if (shouldSaveConfig) {
    saveConfigToFS();
    shouldSaveConfig = false;
    clientMqtt.disconnect();
    setupMqtt();
    connectMqtt();
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
}

void createFS() {
  if (LittleFS.begin()) {
    if (LittleFS.exists("/config.json")) {
      File configFile = LittleFS.open("/config.json", "r");
      if (configFile) {
        g_jsonDoc.clear();
        JsonDocument& json = g_jsonDoc;
        DeserializationError error = deserializeJson(json, configFile);
        configFile.close();

        if (!error) {
          strlcpy(mqtt_server, json[F("mqtt_server")] | "none", sizeof(mqtt_server));
          strlcpy(mqtt_port, json[F("mqtt_port")] | "1883", sizeof(mqtt_port));
          strlcpy(mqtt_user, json[F("mqtt_user")] | "", sizeof(mqtt_user));
          strlcpy(mqtt_pass, json[F("mqtt_pass")] | "", sizeof(mqtt_pass));
          strlcpy(mqtt_client, json[F("mqtt_client")] | "", sizeof(mqtt_client));

          if (json.containsKey(F("mqtt_retain"))) {
            const char* retain_str = json[F("mqtt_retain")] | "true";
            mqtt_retain = (strcmp(retain_str, "true") == 0);
          }
          if (json.containsKey(F("ha_code"))) {
            strlcpy(ha_code, json[F("ha_code")] | "", sizeof(ha_code));
          }
          if (json.containsKey(F("ha_discovery_prefix"))) {
            strlcpy(ha_discovery_prefix, json[F("ha_discovery_prefix")] | "", sizeof(ha_discovery_prefix));
            sanitizeHaPrefix(ha_discovery_prefix);
          }
          ha_domoticz_compat = json[F("ha_domoticz_compat")] | false;
          // v2.1.3: configuraciones antiguas sin panel_lang quedan en Auto
          panel_lang = zoneTextParseSetting(json[F("panel_lang")] | "auto");
          zoneTextSetSetting(panel_lang);

          logSanitizedConfig("LOAD");
        } else {
          addLog(F("failed to load json config"));
        }
      }
    } else {
#if HAS_LOCAL_SECRETS
      if (applySecretsDefaultsIfPresent()) {
        addLog(F("No /config.json found -> initialized from secrets.h"));
        saveConfigToFS();
      }
#endif
    }
  } else {
    addLog(F("failed to mount FS"));
  }
}
