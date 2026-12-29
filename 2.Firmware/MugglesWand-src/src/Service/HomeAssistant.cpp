#include "HomeAssistant.h"
#include "AP_Web.h"
#include "OTA.h"
#ifdef ESP_PLATFORM
#include "DualPrint.h"
#include "HAL/HAL.h"
#endif

#include <Arduino.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <atomic>
#include <esp_mac.h>
#ifdef ESP_PLATFORM
#include <esp_netif.h>
#include <esp_wifi.h>
#endif
#include <mutex>

namespace {
struct Config {
    uint8_t version = 1;
    uint8_t enabled = 0;
    uint16_t port = 1883;
    char ssid[33]{}, wifiKey[64]{}, broker[64]{}, user[32]{}, mqttKey[64]{};
};

struct ScenesConfig {
    uint8_t magic[2] = {'H', 'A'};
    uint8_t version = 1;
    uint8_t count = kLegacyHaSceneCount;
    char names[kMaxHaScenes][kHaSceneNameMaxBytes + 1]{};
};

struct Event {
    int action;
    uint32_t queuedAt;
    uint32_t session;
};

Config active;
ScenesConfig scenes;
std::mutex scenesMutex;
QueueHandle_t events = nullptr;
std::atomic<HaState> state{HaState::Disabled};
std::atomic<uint32_t> session{0};
std::atomic<bool> started{false};
std::atomic<uint8_t> sceneCount{kLegacyHaSceneCount};
std::atomic<uint32_t> discoveryRevision{1};

bool validText(const char *value, size_t capacity)
{
    const size_t length = strnlen(value, capacity);
    if (length == capacity) return false;
    for (size_t i = 0; i < length; ++i) {
        const unsigned char ch = static_cast<unsigned char>(value[i]);
        if (ch < 32 || ch == 127) return false;
    }
    return true;
}

bool valid(const Config &c)
{
    if (c.version != 1 || c.enabled > 1 || !c.port) return false;
    const size_t wifiLength = strnlen(c.wifiKey, sizeof(c.wifiKey));
    if (strnlen(c.ssid, sizeof(c.ssid)) == sizeof(c.ssid) ||
        wifiLength == sizeof(c.wifiKey) ||
        strnlen(c.broker, sizeof(c.broker)) == sizeof(c.broker) ||
        strnlen(c.user, sizeof(c.user)) == sizeof(c.user) ||
        strnlen(c.mqttKey, sizeof(c.mqttKey)) == sizeof(c.mqttKey)) return false;
    if (!c.enabled) return true;
    if (!c.ssid[0] || !c.broker[0] || (wifiLength && wifiLength < 8) ||
        (!c.user[0] && c.mqttKey[0])) return false;
    for (const char *p = c.broker; *p; ++p) {
        if (!isalnum(static_cast<unsigned char>(*p)) && *p != '-' && *p != '.') return false;
    }
    return true;
}

bool validScenes(const ScenesConfig &s)
{
    if (s.magic[0] != 'H' || s.magic[1] != 'A' || s.version != 1) return false;
    if (s.count < kLegacyHaSceneCount || s.count > kMaxHaScenes) return false;
    for (int i = 0; i < kMaxHaScenes; ++i) {
        if (!validText(s.names[i], sizeof(s.names[i]))) return false;
    }
    return true;
}

bool saveScenes(const ScenesConfig &s)
{
    Preferences prefs;
    return prefs.begin("wand-ha", false) && prefs.putBytes("scenes", &s, sizeof(s)) == sizeof(s);
}

bool copyField(char *target, size_t capacity, const char *value)
{
    if (strlen(value) >= capacity) return false;
    for (const char *p = value; *p; ++p) {
        if (static_cast<unsigned char>(*p) < 32 || *p == 127) return false;
    }
    strcpy(target, value);
    return true;
}

bool buildDiscovery(char *out, size_t capacity, const char *id,
                    const char *eventTopic, const char *availability, int count)
{
    if (count < kLegacyHaSceneCount || count > kMaxHaScenes) return false;
    int written = snprintf(out, capacity,
                           "{\"name\":\"Gesture\",\"unique_id\":\"%s_gesture\",\"state_topic\":\"%s\","
                           "\"availability_topic\":\"%s\",\"event_types\":[",
                           id, eventTopic, availability);
    if (written < 0 || static_cast<size_t>(written) >= capacity) return false;
    size_t pos = static_cast<size_t>(written);
    for (int i = 1; i <= count; ++i) {
        written = snprintf(out + pos, capacity - pos, "\"scene_%d\",", i);
        if (written < 0 || static_cast<size_t>(written) >= capacity - pos) return false;
        pos += static_cast<size_t>(written);
    }
    written = snprintf(out + pos, capacity - pos,
                       "\"test\"],\"device\":{\"identifiers\":[\"%s\"],\"name\":\"Muggles' Wand\"}}",
                       id);
    return written >= 0 && static_cast<size_t>(written) < capacity - pos;
}

void testResult(bool sent)
{
    const char *result = sent ? "{\"type\":\"haTest\",\"ok\":true}" : "{\"type\":\"haTest\",\"ok\":false}";
    ap_web_print(result, strlen(result));
}

#ifdef ESP_PLATFORM
constexpr uint32_t kDiagIntervalMs = 60000;
constexpr uint32_t kLeaseRestoreTimeoutMs = 500;
constexpr char kStaIfKey[] = "WIFI_STA_DEF";
constexpr char kLeaseNvsNamespace[] = "dhcp_state";

std::atomic<bool> leaseRestorePending{false};
TimerHandle_t leaseRestoreTimer = nullptr;
bool staEventsRegistered = false;

void copyWifiField(uint8_t *dst, size_t cap, const char *src)
{
    if (!dst || !cap) return;
    if (!src) src = "";
    size_t len = strlen(src);
    if (len < cap) ++len;
    else len = cap;
    memcpy(dst, src, len);
}

bool hasSavedDhcpLease()
{
    Preferences p;
    if (!p.begin(kLeaseNvsNamespace, true)) return false;
    const bool present = p.isKey(kStaIfKey);
    p.end();
    return present;
}

void cancelLeaseRestore()
{
    leaseRestorePending.store(false);
    if (leaseRestoreTimer) xTimerStop(leaseRestoreTimer, 0);
}

void leaseRestoreTimeoutCb(TimerHandle_t)
{
    if (!leaseRestorePending.exchange(false)) return;
    if (OTA_active() || WiFi.status() != WL_IDLE_STATUS) return;
    esp_netif_t *netif = esp_netif_get_handle_from_ifkey(kStaIfKey);
    if (!netif) return;
    DualSerial.println("[HA] DHCP lease reuse timed out, restarting DHCP discover");
    esp_netif_dhcpc_stop(netif);
    esp_netif_dhcpc_start(netif);
}

void onHaWifiEvent(arduino_event_id_t event)
{
    if (event == ARDUINO_EVENT_WIFI_STA_CONNECTED) {
        if (leaseRestorePending.load() && leaseRestoreTimer) {
            xTimerReset(leaseRestoreTimer, 0);
        }
    } else if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP ||
               event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
        cancelLeaseRestore();
    }
}

bool startStaWithLeaseReuse(const char *ssid, const char *password)
{
    if (!ssid || !ssid[0]) return false;
    if (!WiFi.enableSTA(true)) return false;
    if (!leaseRestoreTimer) {
        leaseRestoreTimer = xTimerCreate(
            "ha_dhcp", pdMS_TO_TICKS(kLeaseRestoreTimeoutMs), pdFALSE,
            nullptr, leaseRestoreTimeoutCb);
    }
    if (!staEventsRegistered) {
        WiFi.onEvent(onHaWifiEvent, ARDUINO_EVENT_WIFI_STA_CONNECTED);
        WiFi.onEvent(onHaWifiEvent, ARDUINO_EVENT_WIFI_STA_GOT_IP);
        WiFi.onEvent(onHaWifiEvent, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
        staEventsRegistered = true;
    }
    wifi_config_t cfg = {};
    cfg.sta.scan_method = WIFI_FAST_SCAN;
    cfg.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    cfg.sta.threshold.rssi = -127;
    cfg.sta.threshold.authmode = (password && password[0]) ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    cfg.sta.pmf_cfg.capable = true;
    copyWifiField(cfg.sta.ssid, sizeof(cfg.sta.ssid), ssid);
    if (password && password[0]) copyWifiField(cfg.sta.password, sizeof(cfg.sta.password), password);
    if (esp_wifi_set_config(WIFI_IF_STA, &cfg) != ESP_OK) return false;
    leaseRestorePending.store(hasSavedDhcpLease());
    if (esp_wifi_connect() != ESP_OK) {
        cancelLeaseRestore();
        return false;
    }
    return true;
}

void publishDiagDiscovery(PubSubClient &mqtt, const char *id, const char *availability,
                          const char *batteryTopic, const char *rssiTopic,
                          char *payload, size_t payloadCap)
{
    char topic[72];
    auto publishEntity = [&](const char *component, const char *objectId, const char *fmt, const char *stateTopic) {
        int tw = snprintf(topic, sizeof(topic), "homeassistant/%s/%s/%s/config", component, id, objectId);
        int pw = snprintf(payload, payloadCap, fmt, id, stateTopic, availability, id);
        if (tw > 0 && static_cast<size_t>(tw) < sizeof(topic) &&
            pw > 0 && static_cast<size_t>(pw) < payloadCap) {
            mqtt.publish(topic, payload, true);
        }
    };
    publishEntity("sensor", "battery",
                  "{\"name\":\"Battery\",\"unique_id\":\"%s_battery\",\"state_topic\":\"%s\","
                  "\"value_template\":\"{{ value_json.soc }}\",\"unit_of_measurement\":\"%%\","
                  "\"device_class\":\"battery\",\"state_class\":\"measurement\",\"entity_category\":\"diagnostic\","
                  "\"availability_topic\":\"%s\",\"device\":{\"identifiers\":[\"%s\"],\"name\":\"Muggles' Wand\"}}",
                  batteryTopic);
    publishEntity("sensor", "voltage",
                  "{\"name\":\"Battery Voltage\",\"unique_id\":\"%s_voltage\",\"state_topic\":\"%s\","
                  "\"value_template\":\"{{ value_json.voltage }}\",\"unit_of_measurement\":\"V\","
                  "\"device_class\":\"voltage\",\"state_class\":\"measurement\",\"entity_category\":\"diagnostic\","
                  "\"availability_topic\":\"%s\",\"device\":{\"identifiers\":[\"%s\"],\"name\":\"Muggles' Wand\"}}",
                  batteryTopic);
    publishEntity("binary_sensor", "charging",
                  "{\"name\":\"Charging\",\"unique_id\":\"%s_charging\",\"state_topic\":\"%s\","
                  "\"value_template\":\"{{ value_json.charging }}\",\"payload_on\":\"ON\",\"payload_off\":\"OFF\","
                  "\"device_class\":\"battery_charging\",\"entity_category\":\"diagnostic\","
                  "\"availability_topic\":\"%s\",\"device\":{\"identifiers\":[\"%s\"],\"name\":\"Muggles' Wand\"}}",
                  batteryTopic);
    publishEntity("sensor", "rssi",
                  "{\"name\":\"WiFi RSSI\",\"unique_id\":\"%s_rssi\",\"state_topic\":\"%s\","
                  "\"unit_of_measurement\":\"dBm\",\"device_class\":\"signal_strength\","
                  "\"state_class\":\"measurement\",\"icon\":\"mdi:wifi\",\"entity_category\":\"diagnostic\","
                  "\"availability_topic\":\"%s\",\"device\":{\"identifiers\":[\"%s\"],\"name\":\"Muggles' Wand\"}}",
                  rssiTopic);
}

void publishDiagState(PubSubClient &mqtt, const char *batteryTopic, const char *rssiTopic)
{
    char payload[96];
    const float soc = HAL::MAX17048_getSOC();
    const float voltage = HAL::MAX17048_getVoltage();
    const char *charging = HAL::power_getChargeStatus() ? "ON" : "OFF";
    if (isfinite(soc) && isfinite(voltage)) {
        snprintf(payload, sizeof(payload), "{\"soc\":%.1f,\"voltage\":%.2f,\"charging\":\"%s\"}",
                 soc, voltage, charging);
    } else {
        snprintf(payload, sizeof(payload), "{\"soc\":null,\"voltage\":null,\"charging\":\"%s\"}",
                 charging);
    }
    mqtt.publish(batteryTopic, payload, true);
    snprintf(payload, sizeof(payload), "%d", static_cast<int>(WiFi.RSSI()));
    mqtt.publish(rssiTopic, payload, true);
}
#endif

void runMqtt()
{
    if (OTA_active()) return;
    WiFiClient socket;
    PubSubClient mqtt(socket);
    uint8_t mac[6];
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) != ESP_OK) return;
    char id[24];
    snprintf(id, sizeof(id), "wand_%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    char eventTopic[48], availability[48], discoveryTopic[64], discovery[768];
    snprintf(eventTopic, sizeof(eventTopic), "muggleswand/%s/event", id);
    snprintf(availability, sizeof(availability), "muggleswand/%s/availability", id);
    snprintf(discoveryTopic, sizeof(discoveryTopic), "homeassistant/event/%s/gesture/config", id);
#ifdef ESP_PLATFORM
    char batteryTopic[48], rssiTopic[48];
    snprintf(batteryTopic, sizeof(batteryTopic), "muggleswand/%s/battery", id);
    snprintf(rssiTopic, sizeof(rssiTopic), "muggleswand/%s/rssi", id);
#endif
    if (!mqtt.setBufferSize(1024)) return;
    mqtt.setServer(active.broker, active.port);
    mqtt.setSocketTimeout(2);
    mqtt.setKeepAlive(15);
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
#ifdef ESP_PLATFORM
    if (!startStaWithLeaseReuse(active.ssid, active.wifiKey)) {
        cancelLeaseRestore();
        WiFi.begin(active.ssid, active.wifiKey);
    }
    uint32_t lastDiagAt = 0;
#else
    WiFi.begin(active.ssid, active.wifiKey);
#endif

    uint32_t retryAt = millis(), backoff = 1000;
    uint32_t publishedDiscoveryRevision = 0;
    while (!OTA_active()) {
        if (WiFi.status() != WL_CONNECTED) {
            state = HaState::ConnectingWifi;
            socket.stop();
            retryAt = millis();
            backoff = 1000;
        } else if (state != HaState::Ready || !mqtt.loop()) {
            state = HaState::ConnectingMqtt;
            const uint32_t now = millis();
            if (static_cast<int32_t>(now - retryAt) >= 0) {
                socket.stop();
                mqtt.connected(); // Clear the previous MQTT session before opening a new TCP socket.
                if (socket.connect(active.broker, active.port, 800) &&
                    mqtt.connect(id, active.user[0] ? active.user : nullptr,
                                 active.user[0] ? active.mqttKey : nullptr,
                                 availability, 1, true, "offline")) {
                    state = HaState::Discovering;
                    const uint32_t rev = discoveryRevision.load();
                    if (!OTA_active() &&
                        buildDiscovery(discovery, sizeof(discovery), id, eventTopic, availability, sceneCount.load()) &&
                        mqtt.publish(discoveryTopic, discovery, true) &&
                        mqtt.publish(availability, "online", true)) {
#ifdef ESP_PLATFORM
                        publishDiagDiscovery(mqtt, id, availability, batteryTopic, rssiTopic, discovery, sizeof(discovery));
                        publishDiagState(mqtt, batteryTopic, rssiTopic);
                        lastDiagAt = millis();
#endif
                        publishedDiscoveryRevision = rev;
                        ++session;
                        state = HaState::Ready;
                        backoff = 1000;
                    }
                }
                retryAt = millis() + backoff;
                if (state != HaState::Ready) {
                    state = HaState::ConnectingMqtt;
                    socket.stop();
                    backoff = min(backoff * 2, uint32_t(30000));
                }
            }
        }

        auto syncDiscovery = [&]() -> bool {
            const uint32_t rev = discoveryRevision.load();
            if (rev == publishedDiscoveryRevision) return true;
            if (OTA_active()) return false;
            if (buildDiscovery(discovery, sizeof(discovery), id, eventTopic, availability, sceneCount.load()) &&
                mqtt.publish(discoveryTopic, discovery, true)) {
                publishedDiscoveryRevision = rev;
                return true;
            }
            state = HaState::ConnectingMqtt;
            socket.stop();
            return false;
        };

        if (state == HaState::Ready) {
            syncDiscovery();
#ifdef ESP_PLATFORM
            if (millis() - lastDiagAt >= kDiagIntervalMs) {
                publishDiagState(mqtt, batteryTopic, rssiTopic);
                lastDiagAt = millis();
            }
#endif
        }

        Event event;
        if (xQueueReceive(events, &event, pdMS_TO_TICKS(50)) == pdTRUE) {
            bool sent = false;
            if (!OTA_active() && state == HaState::Ready && event.session == session &&
                WiFi.status() == WL_CONNECTED && millis() - event.queuedAt <= 750 &&
                syncDiscovery()) {
                char payload[32];
                if (event.action == -1) strcpy(payload, "{\"event_type\":\"test\"}");
                else {
                    const int scene = ha_action_to_scene(event.action);
                    if (scene > 0 && scene <= sceneCount.load()) {
                        snprintf(payload, sizeof(payload), "{\"event_type\":\"scene_%d\"}", scene);
                    } else {
                        payload[0] = '\0';
                    }
                }
                if (payload[0]) {
                    sent = mqtt.publish(eventTopic, payload, false);
                    if (!sent) {
                        state = HaState::ConnectingMqtt;
                        socket.stop();
                    }
                }
            }
            if (event.action == -1) testResult(sent);
        }
    }
#ifdef ESP_PLATFORM
    cancelLeaseRestore();
#endif
    socket.stop(); // Broker publishes the last will when the session closes.
}

void worker(void *)
{
    runMqtt();
    state = HaState::Unavailable;
    vTaskDelete(nullptr);
}
}

void ha_init()
{
    active = Config{};
    Preferences prefs;
    Config stored;
    if (prefs.begin("wand-ha", true)) {
        if (prefs.getBytesLength("config") == sizeof(stored) &&
            prefs.getBytes("config", &stored, sizeof(stored)) == sizeof(stored) && valid(stored)) {
            active = stored;
        }
        ScenesConfig storedScenes;
        std::lock_guard<std::mutex> lock(scenesMutex);
        scenes = ScenesConfig{};
        if (prefs.getBytesLength("scenes") == sizeof(storedScenes) &&
            prefs.getBytes("scenes", &storedScenes, sizeof(storedScenes)) == sizeof(storedScenes) &&
            validScenes(storedScenes)) {
            scenes = storedScenes;
        }
        sceneCount = scenes.count;
        ++discoveryRevision;
    } else {
        std::lock_guard<std::mutex> lock(scenesMutex);
        scenes = ScenesConfig{};
        sceneCount = scenes.count;
        ++discoveryRevision;
    }
    state = active.enabled ? HaState::ConnectingWifi : HaState::Disabled;
}

void ha_start()
{
    if (!active.enabled || OTA_active() || started.exchange(true)) return;
    events = xQueueCreate(6, sizeof(Event));
    if (!events || xTaskCreatePinnedToCore(worker, "wand-ha", 6144, nullptr, 1, nullptr, 0) != pdPASS) {
        if (events) vQueueDelete(events);
        events = nullptr;
        state = HaState::Unavailable;
    }
}

bool ha_uses_wifi() { return active.enabled; }
HaState ha_state() { return state; }

HaSave ha_save(char *fields)
{
    char *values[7] = {fields};
    for (size_t i = 1; i < 7; ++i) {
        char *separator = strchr(values[i-1], '\n');
        if (!separator) return HaSave::Invalid;
        *separator = '\0';
        values[i] = separator + 1;
    }
    if (strchr(values[6], '\n') || (strcmp(values[0], "0") && strcmp(values[0], "1"))) return HaSave::Invalid;

    Config c;
    c.enabled = values[0][0] == '1';
    if (c.enabled) {
        unsigned port = 0;
        for (const char *p = values[4]; *p; ++p) {
            if (*p < '0' || *p > '9') return HaSave::Invalid;
            port = port * 10 + *p - '0';
            if (port > 65535) return HaSave::Invalid;
        }
        c.port = port;
        if (!copyField(c.ssid, sizeof(c.ssid), values[1]) ||
            !copyField(c.wifiKey, sizeof(c.wifiKey), values[2]) ||
            !copyField(c.broker, sizeof(c.broker), values[3]) ||
            !copyField(c.user, sizeof(c.user), values[5]) ||
            !copyField(c.mqttKey, sizeof(c.mqttKey), values[6]) || !valid(c)) return HaSave::Invalid;
    }
    Preferences prefs;
    if (!prefs.begin("wand-ha", false) || prefs.putBytes("config", &c, sizeof(c)) != sizeof(c))
        return HaSave::StorageError;
    return HaSave::Saved;
}

bool ha_send(int action)
{
    const int scene = ha_action_to_scene(action);
    if (action != -1 && (scene <= 0 || scene > sceneCount.load())) return false;
    // Snapshot the session before readiness so a reconnect cannot reclassify an old event.
    const Event event{action, millis(), session.load()};
    return state == HaState::Ready && !OTA_active() && xQueueSend(events, &event, 0) == pdTRUE;
}

int ha_scene_count() { return sceneCount.load(); }

bool ha_scene_name(int index, char *out, size_t capacity)
{
    if (!out || capacity == 0 || index < 0) return false;
    std::lock_guard<std::mutex> lock(scenesMutex);
    if (index >= scenes.count) return false;
    const size_t length = strnlen(scenes.names[index], sizeof(scenes.names[index]));
    if (length >= capacity) return false;
    memcpy(out, scenes.names[index], length + 1);
    return true;
}

bool ha_scene_add()
{
    std::lock_guard<std::mutex> lock(scenesMutex);
    if (scenes.count >= kMaxHaScenes) return false;
    ScenesConfig updated = scenes;
    updated.names[updated.count][0] = '\0';
    ++updated.count;
    if (!saveScenes(updated)) return false;
    scenes = updated;
    sceneCount = scenes.count;
    ++discoveryRevision;
    return true;
}

bool ha_scene_remove_last()
{
    std::lock_guard<std::mutex> lock(scenesMutex);
    if (scenes.count <= kLegacyHaSceneCount) return false;
    ScenesConfig updated = scenes;
    --updated.count;
    updated.names[updated.count][0] = '\0';
    if (!saveScenes(updated)) return false;
    scenes = updated;
    sceneCount = scenes.count;
    ++discoveryRevision;
    return true;
}

bool ha_scene_set_name(int index, const char *name)
{
    if (!name || index < 0) return false;
    std::lock_guard<std::mutex> lock(scenesMutex);
    if (index >= scenes.count) return false;
    ScenesConfig updated = scenes;
    if (!copyField(updated.names[index], sizeof(updated.names[index]), name)) return false;
    if (!saveScenes(updated)) return false;
    scenes = updated;
    return true;
}
