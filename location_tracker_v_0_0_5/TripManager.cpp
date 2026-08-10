/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Trip Manager - Implementation
Version : 0.6.0
--------------------------------------------------
*/

#include "TripManager.h"

TripManager tripManager;

TripManager::TripManager()
{
    m_initialized = false;
    m_hasActiveFile = false;
    m_activeFilePath = "";
    m_pointsLogged = 0;
    m_lastSavedLat = 0.0;
    m_lastSavedLon = 0.0;
    m_lastWriteTimestamp = 0;
}

bool TripManager::begin()
{
    logger.info("Trip Manager: Initializing logging layout rules");
    
    // Guard tracking initialization against physical disk availability
    if (!SD_MMC.exists("/trips"))
    {
        logger.error("Trip Manager: Target partition directory /trips missing from cluster");
        return false;
    }

    m_initialized = true;
    logger.info("Trip Manager: Standalone engine successfully online");
    return true;
}

void TripManager::update()
{
    if (!m_initialized) return;

    R15Modem::SpatialData currentGPS = gnssManager.getCoords();
    unsigned long now = millis();

    // Guard path execution until the decoupled GNSS hardware module secures a valid satellite fix
    if (!currentGPS.hasFix) return;

    // Auto-instantiate a fresh trip entry ledger file on disk if one isn't currently active
    if (!m_hasActiveFile)
    {
        if (!startNewTrip()) return;
    }

    // Evaluate structural displacement metrics to filter stationary noise
    float deltaDistance = calculateDistance(currentGPS.latitude, currentGPS.longitude, m_lastSavedLat, m_lastSavedLon);
    bool shouldWrite = (deltaDistance >= DISTANCE_THRESHOLD_METERS) || (now - m_lastWriteTimestamp >= TIME_MAX_THRESHOLD_MS);

    if (shouldWrite)
    {
        // Construct optimized CSV track log entry block
        String csvRow = String(now) + "," +
                        String(currentGPS.latitude, 6) + "," +
                        String(currentGPS.longitude, 6) + "," +
                        String(currentGPS.speedKnots, 2) + "\n";

        m_tripFile.print(csvRow);
        m_pointsLogged++;

        // Shift geometric tracking baseline references
        m_lastSavedLat = currentGPS.latitude;
        m_lastSavedLon = currentGPS.longitude;
        m_lastWriteTimestamp = now;

        // Periodic cluster sync guard to insulate data against sudden motorcycle battery disconnection
        static unsigned long lastFlush = 0;
        if (now - lastFlush >= DISK_FLUSH_INTERVAL_MS)
        {
            lastFlush = now;
            m_tripFile.flush();
        }
    }
}

bool TripManager::startNewTrip()
{
    closeActiveTrip();

    // Standard high-reliability Unix/Timestamp file mapping layout
    String path = "/trips/trip_" + String(millis()) + ".csv";
    logger.info("Trip Manager: Provisioning storage file stream " + path);

    m_tripFile = SD_MMC.open(path, FILE_WRITE);
    if (!m_tripFile)
    {
        logger.error("Trip Manager: Failed to open raw handle to SD cluster block");
        m_hasActiveFile = false;
        return false;
    }

    // Write production data descriptor header schema rows
    m_tripFile.println("System_Time_MS,Latitude,Longitude,Speed_Knots");
    m_tripFile.flush();

    m_activeFilePath = path;
    m_hasActiveFile = true;
    m_pointsLogged = 0;
    m_lastWriteTimestamp = millis();

    logger.info("Trip Manager: Active tracking stream running securely on disk");
    return true;
}

void TripManager::closeActiveTrip()
{
    if (m_hasActiveFile && m_tripFile)
    {
        m_tripFile.flush();
        m_tripFile.close();
        logger.info("Trip Manager: Sync completed. Closed out log session: " + m_activeFilePath);
    }
    m_hasActiveFile = false;
    m_activeFilePath = "";
}

// Haversine high-precision geometric coordinate displacement delta translation logic
float TripManager::calculateDistance(double lat1, double lon1, double lat2, double lon2)
{
    double dLat = (lat2 - lat1) * DEG_TO_RAD;
    double dLon = (lon2 - lon1) * DEG_TO_RAD;
    
    double a = sin(dLat / 2) * sin(dLat / 2) +
               cos(lat1 * DEG_TO_RAD) * cos(lat2 * DEG_TO_RAD) *
               sin(dLon / 2) * sin(dLon / 2);
               
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
    return 6371000.0f * c; // True displacement evaluated in meters
}

bool TripManager::isTrackingActive() const { return m_hasActiveFile; }
String TripManager::getActiveTripFileName() const { return m_activeFilePath; }
uint32_t TripManager::getLoggedPointsCount() const { return m_pointsLogged; }
