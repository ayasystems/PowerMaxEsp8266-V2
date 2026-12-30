/*
 * PowerMaxEsp8266 (PlatformIO v2.1.1)
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 * Rebuild & adaptation date: 2026-12-20
 */

#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <pmax.h>
#include "app_config.h"

struct PanelEventEntry {
  uint8_t num;
  uint8_t total;
  char timeStr[26];
  char source[24];
  char eventStr[36];
};

struct TroubleEventEntry {
  char timeStr[26];
  uint8_t zoneId;
  char zoneName[20];
  uint8_t eventCode;
  char eventStr[32];
};

class MyPowerMax : public PowerMaxAlarm
{
public:
    virtual void OnStatusChange(const PlinkBuffer* Buff) override;
    virtual void OnSytemArmed(unsigned char armType, const char* armTypeStr, unsigned char whoArmed, const char* whoArmedStr) override;
    virtual void OnSytemDisarmed(unsigned char whoDisarmed, const char* whoDisarmedStr) override;
    virtual void OnAlarmStarted(unsigned char alarmType, const char* alarmTypeStr, unsigned char zoneTripped, const char* zoneTrippedStr) override;
    virtual void OnAlarmCancelled(unsigned char whoDisarmed, const char* whoDisarmedStr) override;
    virtual void OnStatusUpdatePanel(const PlinkBuffer* Buff) override;
    virtual void OnStatusUpdateZoneBat(const PlinkBuffer* Buff) override;
    virtual void OnStatusUpdateZoneTamper(const PlinkBuffer* Buff) override;
    virtual void OnStatusUpdateZoneBypassed(const PlinkBuffer* Buff) override;
    virtual void OnEventLog(const PlinkBuffer* Buff) override;
    virtual void OnPanelDateTime(unsigned char year, unsigned char month, unsigned char day, unsigned char hour, unsigned char minutes, unsigned char seconds) override;

    SystemStatus getStat() const { return PowerMaxAlarm::stat; }
    int getPanelType() const { return PowerMaxAlarm::m_iPanelType; }
    int getModelType() const { return PowerMaxAlarm::m_iModelType; }
    int getAlarmState() const { return PowerMaxAlarm::alarmState; }
    unsigned char getAlarmFlags() const { return PowerMaxAlarm::flags; }
    int getAlarmTrippedZones(int i) const { return PowerMaxAlarm::alarmTrippedZones[i]; }
    bool isFlagSet(unsigned char id) const { return (flags & (1 << id)) != 0; }
    const Zone& getAlarmZone(int i) const { return PowerMaxAlarm::zone[i]; }
};

// Shared instances
extern MyPowerMax pm;
extern ESP8266WebServer server;
extern WiFiClient wifiClientMQTT;
extern PubSubClient clientMqtt;
extern char g_jsonOutBuf[MQTT_PACKET_BUFFER_SIZE];
extern StaticJsonDocument<1536> g_jsonDoc;

// Configuration state (persisted in /config.json on LittleFS)
extern char mqtt_server[40];
extern char mqtt_port[6];
extern char mqtt_user[40];
extern char mqtt_pass[40];
extern char mqtt_client[40];
extern bool mqtt_retain;
extern char ha_code[10];
extern char ha_discovery_prefix[33];
extern bool ha_domoticz_compat;
// v2.1.3: idioma de la central para decodificar nombres de zona (PANEL_LANG_*)
extern uint8_t panel_lang;
void sanitizeHaPrefix(char* p);
extern bool shouldSaveConfig;

// Runtime state
extern unsigned long prevMqtt;
extern unsigned long intervalMqtt;
extern int doReboot;
extern unsigned long mqttLastReconnectAttempt;
extern unsigned long mqttReconnectInterval;
extern unsigned long lastHADiscovery;
extern bool haDiscoveryPublished;
extern bool pmConfigWasReady;
extern uint32_t heapBoot;

extern volatile bool deferredPublishStatFlags;
extern volatile unsigned char deferredPublishSingleZone;
extern volatile bool deferredPublishAllZones;

extern int staggeredZoneIndex;
extern bool staggeredZoneActive;
extern int haDiscoveryStep;
extern bool haDiscoveryInProgress;

// Logging & Time helpers (main.cpp)
void addLog(const char* line);
void addLog(const __FlashStringHelper* line);
void addLog(const String& string);
void addLog(byte loglevel, const char* line);
void addLog(byte loglevel, const String& string);
String getFormattedLocalTime(const char* pattern = "%d/%m/%y %H:%M:%S");
bool isTimeSynced();
void saveConfigCallback();

// FS & WiFiManager (fs_config.cpp)
void createFS();
bool saveConfigToFS();
void wifiManagerSetup();
void startOnDemandConfigPortal();

// MQTT & HA Auto-Discovery (mqtt.cpp)
void callbackMqtt(char* topic, byte* payload, unsigned int length);
bool isMqttConfigured();
bool isMqttConnected();
void setupMqtt();
bool connectMqtt();
void publishAlarmStat();
void publishAlarmFlags();
void publishAlarmZones();
void publishAlarmZone(unsigned char ix);
void publishAlarmZone(int ix);
void publishSytemDisarmed(unsigned char whoDisarmed, const char* whoDisarmedStr);
void publishSytemArmed(unsigned char whoArmed, const char* whoArmedStr, unsigned char armType, const char* armTypeStr);
void publishAlarmStarted(unsigned char alarmType, const char* alarmTypeStr, unsigned char zoneTripped, const char* zoneTrippedStr);
void publishAlarmCancelled(unsigned char whoDisarmed, const char* whoDisarmedStr);
const char* getHAAlarmState();
void publishAlarmStateHA();
const char* getHADeviceClass(const Zone& z);
void publishHADiscoveryAlarmPanel();
void publishHADiscoveryModeSelect();
void publishHADiscoveryDiagnostics();
void publishHADiscoveryZone(int ix);
void publishHADiscovery();
