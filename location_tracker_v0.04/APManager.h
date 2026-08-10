/*
--------------------------------------------------
R15 Guardian Firmware
Module  : AP Manager
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
--------------------------------------------------
*/

#ifndef AP_MANAGER_H
#define AP_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>

#include "Config.h"
#include "Logger.h"
#include "WiFiTypes.h"

class APManager
{
public:

    APManager();

    //==================================================
    // Core
    //==================================================

    bool begin();

    void update();

    //==================================================
    // Access Point
    //==================================================

    bool start(
        const String &ssid,
        const String &password,
        uint8_t channel = 1,
        bool hidden = false,
        uint8_t maxConnections = 4
    );

    bool start();

    void stop();

    //==================================================
    // Status
    //==================================================

    bool isRunning() const;

    uint8_t getClientCount() const;

    //==================================================
    // Information
    //==================================================

    String getSSID() const;

    String getIP() const;

    uint8_t getChannel() const;

    R15Network::APInfo getInfo() const;

private:

    R15Network::APInfo info;

    uint8_t getRadioChannel() const;

    bool initialized;
};

extern APManager apManager;

#endif