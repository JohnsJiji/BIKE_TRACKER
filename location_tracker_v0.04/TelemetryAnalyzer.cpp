/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Telemetry Analyzer (Phase 1 GPS Only) - Implementation
Version : 0.8.6
Board   : Waveshare ESP32-S3 SIM7670G LTE V2 + SD Card
--------------------------------------------------
*/

#include "TelemetryAnalyzer.h"

TelemetryAnalyzer telemetryAnalyzer;

TelemetryAnalyzer::TelemetryAnalyzer()
{
    m_initialized = false;
    m_isArmed = false;
    m_lastSpeedKmh = 0.0f;
    m_lastSampleTime = 0;
    m_lastFileWriteTime = 0;
}

bool TelemetryAnalyzer::begin()
{
    logger.info("Telemetry Analyzer: Initializing Phase 1 GPS algorithm matrix");
    
    double savedLat = 0.0, savedLon = 0.0;
    if (loadLastLocation(savedLat, savedLon))
    {
        logger.info("Telemetry Analyzer: Loaded last location fallback: " + String(savedLat,6) + "," + String(savedLon,6));
    }

    m_lastSampleTime = millis();
    m_initialized = true;
    
    armAntiTheft();
    return true;
}

void TelemetryAnalyzer::update()
{
    if (!m_initialized) return;

    R15Modem::SpatialData currentGPS = gnssManager.getCoords();
    unsigned long now = millis();
    float dt = (float)(now - m_lastSampleTime) / 1000.0f;

    if (!currentGPS.hasFix || dt <= 0.1f) return;
    m_lastSampleTime = now;

    m_metrics.speedKmh = currentGPS.speedKnots * 1.852f;

    // 1. Calculate Software Linear Acceleration Delta G-Force Vector ($a = dv/dt$)
    float deltaSpeedMs = (m_metrics.speedKmh - m_lastSpeedKmh) / 3.6f; 
    float accelMs2 = deltaSpeedMs / dt;
    m_metrics.accelerationG = accelMs2 / 9.80665f; 
    m_lastSpeedKmh = m_metrics.speedKmh;

    // 2. Real-Time Telemetry Monitor: Print current calculations periodically to console
    static unsigned long lastTracePrint = 0;
    if (now - lastTracePrint >= 2000) // Output a clean telemetry snapshot every 2 seconds
    {
        lastTracePrint = now;
        Serial.print(F("[ANALYZER] Speed: ")); Serial.print(m_metrics.speedKmh, 1); Serial.print(F(" km/h | "));
        Serial.print(F("Calculated G-Force: ")); Serial.print(m_metrics.accelerationG, 3); Serial.println(F(" G"));
    }

    // 3. Continuous Anti-Theft Geofence Displacement Evaluator
    if (m_isArmed && m_metrics.anchorLat != 0.0)
    {
        float driftDistanceMeters = calculateDistance(currentGPS.latitude, currentGPS.longitude, m_metrics.anchorLat, m_metrics.anchorLon);
        if (driftDistanceMeters > 15.0f) 
        {
            m_metrics.state = R15Analytics::BikeState::THEFT_ALARM;
            logger.error("ANTI-THEFT ALERT: Vehicle displacement geofence breach detected!");
        }
    }

    // 4. State Machine Engine Evaluation & Alert Logger Triggering
    if (m_metrics.state != R15Analytics::BikeState::THEFT_ALARM)
    {
        if (m_metrics.speedKmh < 1.0f)
        {
            m_metrics.state = m_isArmed ? R15Analytics::BikeState::PARKED : R15Analytics::BikeState::STATIONARY_IDLE;
        }
        else if (m_metrics.accelerationG >= 0.25f)  
        {
            m_metrics.state = R15Analytics::BikeState::HARD_ACCEL;
            logger.warn("RIDING DYNAMICS: Hard Acceleration Event Triggered! (" + String(m_metrics.accelerationG, 2) + " G)");
        }
        else if (m_metrics.accelerationG <= -0.45f) 
        {
            m_metrics.state = R15Analytics::BikeState::HARD_BRAKE;
            logger.error("SAFETY CRITERIA: Hard Braking / Sudden Stop Triggered! (" + String(m_metrics.accelerationG, 2) + " G)");
        }
        else                                      
        {
            m_metrics.state = R15Analytics::BikeState::RIDING_NORMAL;
        }
    }

    // 5. Local SD Permanent Last Location Storage Backup
    if (now - m_lastFileWriteTime >= BACKUP_INTERVAL_MS)
    {
        m_lastFileWriteTime = now;
        saveLastLocation(currentGPS.latitude, currentGPS.longitude);
    }
}

void TelemetryAnalyzer::armAntiTheft()
{
    m_isArmed = true;
    R15Modem::SpatialData currentGPS = gnssManager.getCoords();
    if (currentGPS.hasFix)
    {
        m_metrics.anchorLat = currentGPS.latitude;
        m_metrics.anchorLon = currentGPS.longitude;
        logger.info("Anti-Theft System: Armed. Geofence anchor set.");
    }
}

void TelemetryAnalyzer::disarmAntiTheft()
{
    m_isArmed = false;
    m_metrics.anchorLat = 0.0;
    m_metrics.anchorLon = 0.0;
    if (m_metrics.state == R15Analytics::BikeState::THEFT_ALARM)
    {
        m_metrics.state = R15Analytics::BikeState::STATIONARY_IDLE;
    }
    logger.info("Anti-Theft System: Disarmed safely.");
}

void TelemetryAnalyzer::saveLastLocation(double lat, double lon)
{
    File file = SD_MMC.open("/config/last_loc.txt", FILE_WRITE);
    if (file)
    {
        file.print(String(lat, 6) + "," + String(lon, 6));
        file.close();
    }
}

bool TelemetryAnalyzer::loadLastLocation(double &lat, double &lon)
{
    if (!SD_MMC.exists("/config/last_loc.txt")) return false;
    File file = SD_MMC.open("/config/last_loc.txt", FILE_READ);
    if (!file) return false;

    String content = file.readString();
    file.close();

    int commaIdx = content.indexOf(',');
    if (commaIdx == -1) return false;

    lat = content.substring(0, commaIdx).toDouble();
    lon = content.substring(commaIdx + 1).toDouble();
    return true;
}

float TelemetryAnalyzer::calculateDistance(double lat1, double lon1, double lat2, double lon2)
{
    double dLat = (lat2 - lat1) * DEG_TO_RAD;
    double dLon = (lon2 - lon1) * DEG_TO_RAD;
    double a = sin(dLat/2) * sin(dLat/2) + cos(lat1*DEG_TO_RAD) * cos(lat2*DEG_TO_RAD) * sin(dLon/2) * sin(dLon/2);
    return 6371000.0f * (2 * atan2(sqrt(a), sqrt(1-a))); 
}

R15Analytics::VehicleMetrics TelemetryAnalyzer::getMetrics() const { return m_metrics; }
