#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsClient.h>
#include <WiFi.h>

#include "gate_controller.h"

namespace {

constexpr uint8_t kPinLimitClosedN = 2;
constexpr uint8_t kPinLimitOpenN = 3;
constexpr uint8_t kPinOpenFullDrv = 4;
constexpr uint8_t kPinOpenPedDrv = 5;
constexpr uint8_t kPinStatusLed = 7;
constexpr uint8_t kPinBootBtn = 9;

Preferences prefs;
WebServer server(80);
WebSocketsClient wsClient;
movet::GateController controller;

String deviceId;
String apiToken;
String wifiSsid;
String wifiPass;
String cloudHost;
uint16_t cloudPort = 443;
bool cloudEnabled = false;
uint32_t lastPushMs = 0;

bool isAuthorized() {
    if (apiToken.length() == 0) return false;
    String auth = server.header("Authorization");
    return auth == ("Bearer " + apiToken);
}

String buildStateJson() {
    const auto& st = controller.state();
    JsonDocument doc;
    doc["device_id"] = deviceId;
    doc["position"] = movet::position_to_string(st.position);
    doc["limit_closed"] = st.limit_closed;
    doc["limit_open"] = st.limit_open;
    doc["pulse_full_active"] = st.pulse_full_active;
    doc["pulse_ped_active"] = st.pulse_ped_active;
    doc["pulse_ms"] = st.pulse_ms;
    doc["max_travel_s"] = st.max_travel_s;
    doc["auto_close_s"] = st.auto_close_s;
    doc["open_too_long"] = st.open_too_long;
    doc["fault"] = st.fault;
    doc["cycle_count"] = st.cycle_count;
    doc["uptime_s"] = millis() / 1000U;
    String out;
    serializeJson(doc, out);
    return out;
}

void applyCommandJson(const String& body) {
    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
        return;
    }
    const uint32_t now = millis();
    if (doc["pulse_ms"].is<uint32_t>()) {
        controller.set_pulse_ms(doc["pulse_ms"].as<uint32_t>());
        prefs.putUInt("pulse_ms", controller.state().pulse_ms);
    }
    if (doc["max_travel_s"].is<uint32_t>()) {
        controller.set_max_travel_s(doc["max_travel_s"].as<uint32_t>());
        prefs.putUInt("max_travel_s", controller.state().max_travel_s);
    }
    if (doc["auto_close_s"].is<uint32_t>()) {
        controller.set_auto_close_s(doc["auto_close_s"].as<uint32_t>());
        prefs.putUInt("auto_close_s", controller.state().auto_close_s);
    }
    if (doc["action"].is<const char*>()) {
        String act = doc["action"].as<String>();
        uint32_t overridePulse = doc["override_pulse_ms"] | 0U;
        if (act == "open") {
            controller.open_gate(now);
        } else if (act == "close") {
            controller.close_gate(now);
        } else if (act == "stop") {
            controller.stop_gate(now);
        } else if (act == "toggle_full") {
            controller.trigger_full(now, overridePulse);
        } else if (act == "pedestrian") {
            controller.trigger_pedestrian(now, overridePulse);
        } else if (act == "clear_fault") {
            controller.clear_fault(now);
        }
    }
}

void pushCloudState() {
    if (!cloudEnabled || !wsClient.isConnected()) {
        return;
    }
    String payload = "{\"type\":\"state\",\"data\":" + buildStateJson() + "}";
    wsClient.sendTXT(payload);
}

void setupHttpApi() {
    const char* headerKeys[] = {"Authorization"};
    server.collectHeaders(headerKeys, 1);

    server.on("/api/v1/state", HTTP_GET, []() {
        server.send(200, "application/json", buildStateJson());
    });
    server.on("/api/v1/command", HTTP_POST, []() {
        if (!isAuthorized()) {
            server.send(401, "application/json", "{\"error\":\"unauthorized\"}");
            return;
        }
        applyCommandJson(server.arg("plain"));
        pushCloudState();
        server.send(200, "application/json", buildStateJson());
    });
    server.on("/", HTTP_GET, []() {
        String html = "<!doctype html><meta charset=utf-8><title>Movet</title>"
                      "<h1>Limen Movet (" + deviceId + ")</h1>"
                      "<p>Local gate API active at <code>/api/v1/state</code>.</p>";
        server.send(200, "text/html", html);
    });
    server.begin();
}

void onWsEvent(WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
        pushCloudState();
    } else if (type == WStype_TEXT) {
        String msg(reinterpret_cast<const char*>(payload), length);
        applyCommandJson(msg);
        pushCloudState();
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    // Wi-Fi only (no BLE): explicitly disable Bluetooth
    btStop();

    pinMode(kPinLimitClosedN, INPUT_PULLUP);
    pinMode(kPinLimitOpenN, INPUT_PULLUP);
    pinMode(kPinOpenFullDrv, OUTPUT);
    pinMode(kPinOpenPedDrv, OUTPUT);
    pinMode(kPinStatusLed, OUTPUT);
    pinMode(kPinBootBtn, INPUT_PULLUP);
    digitalWrite(kPinOpenFullDrv, LOW);
    digitalWrite(kPinOpenPedDrv, LOW);

    prefs.begin("movet", false);
    uint64_t mac = ESP.getEfuseMac();
    char idBuf[24];
    snprintf(idBuf, sizeof(idBuf), "movet-%04x", static_cast<uint16_t>(mac & 0xFFFF));
    deviceId = prefs.getString("device_id", idBuf);
    apiToken = prefs.getString("api_token", "change-me-on-provisioning");

    controller.set_pulse_ms(prefs.getUInt("pulse_ms", 500));
    controller.set_max_travel_s(prefs.getUInt("max_travel_s", 35));
    controller.set_auto_close_s(prefs.getUInt("auto_close_s", 0));

    wifiSsid = prefs.getString("wifi_ssid", "");
    wifiPass = prefs.getString("wifi_pass", "");
    cloudHost = prefs.getString("cloud_host", "");
    cloudPort = prefs.getUShort("cloud_port", 443);

    if (wifiSsid.length() > 0) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
            delay(100);
        }
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (MDNS.begin(deviceId.c_str())) {
            MDNS.addService("movet", "tcp", 80);
            MDNS.addServiceTxt("movet", "tcp", "id", deviceId);
        }
        if (cloudHost.length() > 0) {
            cloudEnabled = true;
            String path = "/ws/device?id=" + deviceId + "&token=" + apiToken;
            wsClient.beginSSL(cloudHost.c_str(), cloudPort, path.c_str());
            wsClient.onEvent(onWsEvent);
            wsClient.setReconnectInterval(5000);
        }
    } else {
        WiFi.mode(WIFI_AP);
        String apPass = prefs.getString("ap_pass", "movet-setup-2026");
        WiFi.softAP(deviceId.c_str(), apPass.c_str());
    }

    setupHttpApi();
}

void loop() {
    const uint32_t now = millis();
    const bool limitClosed = (digitalRead(kPinLimitClosedN) == LOW);
    const bool limitOpen = (digitalRead(kPinLimitOpenN) == LOW);
    const bool posChanged = controller.tick(now, limitClosed, limitOpen);

    const auto out = controller.outputs();
    digitalWrite(kPinOpenFullDrv, out.open_full_drv ? HIGH : LOW);
    digitalWrite(kPinOpenPedDrv, out.open_ped_drv ? HIGH : LOW);
    digitalWrite(kPinStatusLed, (controller.state().fault || out.open_full_drv || out.open_ped_drv) ? HIGH : LOW);

    server.handleClient();
    if (cloudEnabled) {
        wsClient.loop();
        if (posChanged || (now - lastPushMs >= 15000U)) {
            pushCloudState();
            lastPushMs = now;
        }
    }
    delay(5);
}
