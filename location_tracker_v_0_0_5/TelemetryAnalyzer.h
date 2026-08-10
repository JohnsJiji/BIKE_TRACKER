#ifndef TELEMETRY_ANALYZER_H
#define TELEMETRY_ANALYZER_H

#include <Arduino.h>
#include <SD_MMC.h>

#include "GNSSManager.h"
#include "Logger.h"
#include "CloudAPIClient.h"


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


    //==================================================
    // CORE
    //==================================================

    bool begin();

    void update();


    //==================================================
    // ANTI-THEFT
    //==================================================

    void armAntiTheft();

    void disarmAntiTheft();


    //==================================================
    // DATA
    //==================================================

    R15Analytics::VehicleMetrics getMetrics() const;


    bool loadLastLocation(
        double &lat,
        double &lon
    );


private:

    //==================================================
    // STORAGE
    //==================================================

    void saveLastLocation(
        double lat,
        double lon
    );


    //==================================================
    // DISTANCE
    //==================================================

    float calculateDistance(
        double lat1,
        double lon1,
        double lat2,
        double lon2
    );


    //==================================================
    // CLOUD
    //==================================================

    void transmitCloudLocation(
        const R15Modem::SpatialData &gps
    );


private:

    //==================================================
    // STATE
    //==================================================

    bool m_initialized;

    bool m_isArmed;


    //==================================================
    // TELEMETRY
    //==================================================

    R15Analytics::VehicleMetrics m_metrics;


    //==================================================
    // SPEED HISTORY
    //==================================================

    float m_lastSpeedKmh;


    //==================================================
    // TIMERS
    //==================================================

    unsigned long m_lastSampleTime;

    unsigned long m_lastFileWriteTime;

    unsigned long m_lastCloudTransmission;


    //==================================================
    // INTERVALS
    //==================================================

    static constexpr uint32_t BACKUP_INTERVAL_MS = 10000;

    static constexpr uint32_t CLOUD_INTERVAL_MS = 10000;
};


extern TelemetryAnalyzer telemetryAnalyzer;


#endif // TELEMETRY_ANALYZER_H