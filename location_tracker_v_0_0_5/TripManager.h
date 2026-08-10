/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Trip Manager - Header
Version : 0.6.0
Board   : Waveshare ESP32-S3 SIM7670G LTE V2
--------------------------------------------------
*/

#ifndef TRIP_MANAGER_H
#define TRIP_MANAGER_H

#include <Arduino.h>
#include <FS.h>
#include <SD_MMC.h>
#include "GNSSManager.h"
#include "Logger.h"

class TripManager 
{
public:
    TripManager();

    bool begin();
    void update();
    
    // Manual overrides for custom trip segmentation
    bool startNewTrip();
    void closeActiveTrip();

    bool isTrackingActive() const;
    String getActiveTripFileName() const;
    uint32_t getLoggedPointsCount() const;

private:
    bool openTripFile(const String& path);
    float calculateDistance(double lat1, double lon1, double lat2, double lon2);

private:
    bool m_initialized;
    bool m_hasActiveFile;
    File m_tripFile;
    String m_activeFilePath;
    uint32_t m_pointsLogged;
    
    // Tracking parameters to prevent point stacking when vehicle is static
    double m_lastSavedLat;
    double m_lastSavedLon;
    unsigned long m_lastWriteTimestamp;

    // Production logic thresholds
    static constexpr float DISTANCE_THRESHOLD_METERS = 5.0f; // Minimal displacement to trigger disk write
    static constexpr uint32_t TIME_MAX_THRESHOLD_MS = 30000; // Force sync write every 30s regardless of displacement
    static constexpr uint32_t DISK_FLUSH_INTERVAL_MS = 15000; // Flush data onto physical clusters periodically
};

extern TripManager tripManager;

#endif // TRIP_MANAGER_H
