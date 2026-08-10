/* R15 Guardian Firmware - AP Manager - v0.3.0 */
#ifndef AP_MANAGER_H
#define AP_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"
#include "Logger.h"
#include "WiFiTypes.h"

class APManager {
public:
    APManager();
    bool begin();
    void update();

    bool start(const String& ssid, const String& password, uint8_t channel = 1, bool hidden = false, uint8_t maxConnections = 4);
    bool start();
    void stop();

    bool isRunning() const;
    uint8_t getClientCount() const;
    String getSSID() const;
    String getIP() const;
    uint8_t getChannel() const;
    R15Network::APInfo getInfo() const;

private:
    R15Network::APInfo info;
    bool initialized;
    uint8_t getRadioChannel() const;
};

extern APManager apManager;
#endif
