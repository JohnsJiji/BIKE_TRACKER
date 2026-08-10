/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Telemetry Analyzer (Phase 1 GPS Only) - Header
Version : 0.8.5
Board   : Waveshare ESP32-S3 SIM7670G LTE V2 + SD Card
--------------------------------------------------
*/

#ifndef TELEMETRY_ANALYZER_H
#define TELEMETRY_ANALYZER_H

#include <Arduino.h>
#include <SD_MMC.h>
#include "GNSSManager.h"
#include "Logger.h"

namespace R15Analytics 
{
    enum class BikeState : uint8_t 
    {
        PARKED = 0,
        STATIONARY_IDLE,
        RIDING_NORMAL,
        HARD_ACCEL,
        HARD_BRAKE,
        THEFT_ALARM
    };

    struct VehicleMetrics 
    {
        float speedKmh = 0.0f;
        float accelerationG = 0.0f; 
        BikeState state = BikeState::PARKED;
        double anchorLat = 0.0;
        double anchorLon = 0.0;
    };
}

class TelemetryAnalyzer 
{
public:
    TelemetryAnalyzer();

    bool begin();
    void update();

    // Anti-theft manual arming control toggles
    void armAntiTheft();
    void disarmAntiTheft();
    
    R15Analytics::VehicleMetrics getMetrics() const;
    bool loadLastLocation(double &lat, double &lon);

private:
    void saveLastLocation(double lat, double lon);
    float calculateDistance(double lat1, double lon1, double lat2, double lon2);

private:
    bool m_initialized;
    bool m_isArmed;
    R15Analytics::VehicleMetrics m_metrics;
    
    // Performance delta historical tracking variables
    float m_lastSpeedKmh;
    unsigned long m_lastSampleTime;
    unsigned long m_lastFileWriteTime;

    static constexpr uint32_t BACKUP_INTERVAL_MS = 10000; // Save last location every 10s
};

extern TelemetryAnalyzer telemetryAnalyzer;

#endif // TELEMETRY_ANALYZER_H
