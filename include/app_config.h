/*
 * PowerMaxEsp8266 (PlatformIO v2.1.1)
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 * Rebuild & adaptation date: 2026-12-20
 */

#pragma once

#include <Arduino.h>
#include <IPAddress.h>

// Firmware version
// v2.1.3: nombres de zona con caracteres especiales (issue #1)
// static constexpr const char* FW_VERSION = "2.1.2";
static constexpr const char* FW_VERSION = "2.1.3";

// Telnet allows to see debug logs via network; also allows CONTROL if PM_ALLOW_CONTROL is defined
#define PM_ENABLE_TELNET_ACCESS

// Enables control over the alarm system; when commented out, alarm is read-only
#define PM_ALLOW_CONTROL

// Enables flashing of ESP via ArduinoOTA (WiFi)
#define PM_ENABLE_OTA_UPDATES

// Enables multicast UDP packet on LAN with notifications
//#define PM_ENABLE_LAN_BROADCAST
#define PM_LAN_BROADCAST_PORT 23127

// MQTT packet buffer size (matches -DMQTT_MAX_PACKET_SIZE=1280 and PubSubClient::setBufferSize)
static constexpr size_t MQTT_PACKET_BUFFER_SIZE = 1280;
static constexpr uint16_t MQTT_TCP_TIMEOUT_MS = 1500;

// Fixed-size RAM ring buffers for panel events & trouble history (zero heap fragmentation)
static constexpr size_t PANEL_EVENT_LOG_MAX = 24;
static constexpr size_t TROUBLE_HISTORY_MAX = 12;

// MQTT reconnection with exponential backoff
static constexpr unsigned long MQTT_RECONNECT_INITIAL_INTERVAL = 5000;
static constexpr unsigned long MQTT_RECONNECT_MAX_INTERVAL = 60000;

// WiFi monitoring
static constexpr unsigned long WIFI_CHECK_INTERVAL = 30000;      // 30s
static constexpr unsigned long WIFI_REBOOT_TIMEOUT = 300000;     // 5 min
static constexpr unsigned long WIFI_CONFIG_PORTAL_TIMEOUT = 180; // 3 min

// Telnet idle timeout (drops zombie TCP sessions)
static constexpr unsigned long TELNET_IDLE_TIMEOUT_MS = 600000UL; // 10 min

// Heap monitoring
static constexpr uint32_t HEAP_CRITICAL_THRESHOLD = 4096; // reboot if free heap < 4KB

// Native SNTP configuration (Europe/Madrid: CET/CEST)
static constexpr const char* NTP_TZ_INFO = "CET-1CEST,M3.5.0,M10.5.0/3";
static constexpr const char* NTP_SERVER = "europe.pool.ntp.org";
static constexpr unsigned long NTP_SYNC_INTERVAL = 3600000; // 1 hour

// MQTT LWT (Last Will and Testament) for Home Assistant availability
#define MQTT_AVAILABILITY_TOPIC "powermax/availability"
#define MQTT_LWT_ONLINE "online"
#define MQTT_LWT_OFFLINE "offline"

// Home Assistant MQTT Auto-Discovery
#define HA_DISCOVERY_PREFIX "homeassistant"
#define HA_ALARM_STATE_TOPIC "powermax/alarm_state"
static constexpr unsigned long HA_DISCOVERY_INTERVAL = 1800000; // 30 min

// Serial comm health monitoring
static constexpr unsigned long SERIAL_COMM_WARN_INTERVAL = 120000;    // 2 min
static constexpr unsigned long SERIAL_COMM_RESTORE_INTERVAL = 180000; // 3 min

// Printf / streaming buffer size
#define PRINTF_BUF 512

// v2.1.0: automatic panel event log fetch & MQTT troubles
#define AUTO_EVENTLOG_FIRST_DELAY_MS (30UL * 1000UL)
#define AUTO_EVENTLOG_INTERVAL_MS (6UL * 3600UL * 1000UL)
#define AUTO_EVENTLOG_RETRY_MS (60UL * 1000UL)
#define MQTT_TROUBLES_TOPIC "powermax/troubles"
#define TROUBLES_CHECK_INTERVAL_MS 3000UL
#define TROUBLES_PAYLOAD_MAX 900
