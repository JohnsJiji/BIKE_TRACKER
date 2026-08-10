/*
--------------------------------------------------
R15 Guardian Firmware
Module  : GNSS Positioning Layer - Header
Version : 0.7.9
Board   : Waveshare ESP32-S3 SIM7670G LTE V2
--------------------------------------------------
*/

#ifndef GNSS_MANAGER_H
#define GNSS_MANAGER_H

#include <Arduino.h>
#include "Config.h" // Ensures global configuration settings are pulled first
#include "LTEModemCore.h"
#include "Logger.h"

namespace R15Modem 
{
    struct SpatialData 
    {
        bool hasFix = false;
        double latitude = 0.0;
        double longitude = 0.0;
        float speedKnots = 0.0;
    };
}

class GNSSManager 
{
public:
    GNSSManager();

    bool begin();
    void update();
    void setPower(bool enable);

    R15Modem::SpatialData getCoords() const;

private:
    void parseNMEATelemetry();
    void evaluateDropoutState();

private:
    bool m_active;
    bool m_gpsCoreReady;
    R15Modem::SpatialData m_location;
    unsigned long m_lastParserTick;

    // Data tokens to handle fly-wheel settle backup state cache tracking
    double m_lastValidLat;
    double m_lastValidLon;
    float m_lastValidSpeed;
    uint8_t m_dropoutCounter;

    // FIXED: Duplicate local definition removed to prevent preprocessor collisions with Config.h
};

extern GNSSManager gnssManager;

#endif // GNSS_MANAGER_H
