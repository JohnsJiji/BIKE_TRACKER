#include "APManager.h"
#include <esp_wifi.h>

APManager apManager;

APManager::APManager() : initialized(false) {}

bool APManager::begin() {
    if (initialized) return true;
    info = R15Network::APInfo();
    info.channel = getRadioChannel();
    initialized = true;
    logger.info("AP Manager: ready");
    return true;
}

void APManager::update() {
    if (!initialized || !info.running) return;
    info.clients = static_cast<uint8_t>(WiFi.softAPgetStationNum());
    info.ip = WiFi.softAPIP().toString();
    const uint8_t channel = getRadioChannel();
    if (channel) info.channel = channel;
}

bool APManager::start() {
    return start(DEFAULT_AP_NAME, DEFAULT_AP_PASSWORD, 1, false, 4);
}

bool APManager::start(const String& ssid, const String& password, uint8_t channel, bool hidden, uint8_t maxConnections) {
    if (!initialized || ssid.isEmpty()) return false;
    if (!password.isEmpty() && password.length() < 8) return false;
    if (channel < 1 || channel > 13 || maxConnections == 0) return false;

    // Keep STA alive; ESP32 has one shared 2.4 GHz radio.
    WiFi.mode(WIFI_AP_STA);
    delay(20);

    if (info.running) stop();

    const bool ok = password.isEmpty()
        ? WiFi.softAP(ssid.c_str(), nullptr, channel, hidden, maxConnections)
        : WiFi.softAP(ssid.c_str(), password.c_str(), channel, hidden, maxConnections);

    if (!ok) {
        info = R15Network::APInfo();
        info.channel = getRadioChannel();
        logger.error("AP Manager: failed to start");
        return false;
    }

    info.running = true;
    info.ssid = ssid;
    info.ip = WiFi.softAPIP().toString();
    info.clients = static_cast<uint8_t>(WiFi.softAPgetStationNum());
    info.channel = getRadioChannel();
    if (!info.channel) info.channel = channel;

    logger.info("AP Manager: started at " + info.ip);
    return true;
}

void APManager::stop() {
    if (!info.running) return;
    WiFi.softAPdisconnect(true);
    info.running = false;
    info.clients = 0;
    info.ip = "";
    info.channel = getRadioChannel();
    logger.info("AP Manager: stopped");
}

bool APManager::isRunning() const { return info.running; }
uint8_t APManager::getClientCount() const { return info.running ? info.clients : 0; }
String APManager::getSSID() const { return info.ssid; }
String APManager::getIP() const { return info.ip; }
uint8_t APManager::getChannel() const { return info.channel; }
R15Network::APInfo APManager::getInfo() const { return info; }

uint8_t APManager::getRadioChannel() const {
    uint8_t primary = 0;
    wifi_second_chan_t secondary = WIFI_SECOND_CHAN_NONE;
    return esp_wifi_get_channel(&primary, &secondary) == ESP_OK ? primary : 0;
}
