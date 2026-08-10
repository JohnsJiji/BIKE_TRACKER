/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Station Manager
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
--------------------------------------------------
*/
#ifndef STATION_MANAGER_H
#define STATION_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>

#include "Config.h"
#include "Logger.h"
#include "WiFiTypes.h"
#include "WiFiStorage.h"

class StationManager
{
public:

    StationManager();

    //==================================================
    // Core
    //==================================================

    bool begin();

    void update();

    //==================================================
    // Connection
    //==================================================

    bool connect();

    bool connect(
        const String &ssid,
        const String &password
    );

    void disconnect();

    //==================================================
    // Status
    //==================================================

    bool isConnected() const;

    bool isConnecting() const;

    R15Network::State getState() const;

    //==================================================
    // Information
    //==================================================

    String getSSID() const;

    String getHostname() const;

    String getIP() const;

    String getGateway() const;

    String getDNS() const;

    String getMAC() const;

    int32_t getRSSI() const;

    uint8_t getChannel() const;

    R15Network::StationInfo getInfo() const;

private:

    void updateInformation();

    R15Network::StationInfo info;

    unsigned long connectStart;

    unsigned long lastReconnect;

    bool reconnectEnabled;

    uint8_t getRadioChannel() const;

    void clearConnectionInformation();

    String password;
};

extern StationManager stationManager;

#endif