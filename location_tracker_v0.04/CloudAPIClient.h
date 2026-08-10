/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Cloud API HTTP Client - Header
Version : 1.2.0
--------------------------------------------------
*/

#ifndef CLOUD_API_CLIENT_H
#define CLOUD_API_CLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "Config.h"
#include "LTEModemCore.h"
#include "GNSSManager.h"
#include "TelemetryAnalyzer.h"
#include "Logger.h"

namespace R15Cloud
{
    enum class RouteMode : uint8_t
    {
        OFFLINE = 0,
        VIA_WIFI,
        VIA_LTE
    };
}

class CloudAPIClient
{
public:
    CloudAPIClient();

    bool begin();
    void update();
    
    R15Cloud::RouteMode getActiveRouteMode() const;
    uint32_t getSuccessfulTransmissionsCount() const;

private:
    void processWiFiTransmission(const String& payload);
    void processLteTransmission(const String& payload);
    bool checkLteReadyState();

private:
    bool m_initialized;
    uint32_t m_transmitCount;
    unsigned long m_lastTickTime;
    
    // Cellular Bearer State Registers
    bool m_lteNetworkAttached;
    bool m_lteBearerOpen;
};

extern CloudAPIClient cloudAPIClient;

#endif // CLOUD_API_CLIENT_H
