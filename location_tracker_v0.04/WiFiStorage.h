
/*
--------------------------------------------------
R15 Guardian Firmware
Module  : WiFi Storage
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
License : MIT
--------------------------------------------------
*/
#ifndef WIFI_STORAGE_H
#define WIFI_STORAGE_H

#include <Arduino.h>
#include <Preferences.h>

#include "WiFiTypes.h"

class WiFiStorage
{
public:

    WiFiStorage();

    //==================================================
    // Core
    //==================================================

    bool begin();

    void end();

    //==================================================
    // Credentials
    //==================================================

    bool saveCredentials(
        const R15Network::Credentials& credentials
    );

    bool loadCredentials(
        R15Network::Credentials& credentials
    );

    bool hasCredentials();

    bool clearCredentials();

    //==================================================
    // Individual Values
    //==================================================

    String loadSSID();

    String loadPassword();

    String loadHostname();

    //==================================================
    // Status
    //==================================================

    bool isReady() const;

private:

    Preferences preferences;

    bool ready;

    static constexpr const char* NAMESPACE = "wifi";

    static constexpr const char* KEY_SSID =
        "ssid";

    static constexpr const char* KEY_PASSWORD =
        "password";

    static constexpr const char* KEY_HOSTNAME =
        "hostname";
};

extern WiFiStorage wifiStorage;

#endif