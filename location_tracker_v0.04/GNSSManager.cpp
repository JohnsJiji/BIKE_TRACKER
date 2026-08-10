/*
--------------------------------------------------
R15 Guardian Firmware
Module  : GNSS Positioning Layer - Implementation
Version : 0.7.9
Board   : Waveshare ESP32-S3 SIM7670G LTE V2
--------------------------------------------------
*/

#include "GNSSManager.h"

GNSSManager gnssManager;

GNSSManager::GNSSManager()
{
    m_active = false;
    m_gpsCoreReady = false;
    m_lastParserTick = 0;
    m_lastValidLat = 0.0;
    m_lastValidLon = 0.0;
    m_lastValidSpeed = 0.0f;
    m_dropoutCounter = 0;
}

bool GNSSManager::begin()
{
    logger.info("GNSS Subsystem: Tracker framework initialized");
    m_active = true;
    return true;
}

void GNSSManager::setPower(bool enable)
{
    if (!m_active || !lteModemCore.isPoweredOn()) return;
    
    String response;
    if (enable)
    {
        Serial.println(F("\n>>> GNSS INITIALIZATION SEQUENCE STARTING <<<"));
        lteModemCore.sendATCommand("AT+CGNSSPWR=1", response, 500);
        delay(100);
        lteModemCore.sendATCommand("AT+CGNSSMODE=1", response, 500);
        
        m_gpsCoreReady = true;
        logger.info("GNSS Subsystem: Core satellite engine powered ON successfully");
        Serial.println(F(">>> GNSS INITIALIZATION SEQUENCE COMPLETE <<<\n"));
    }
    else
    {
        lteModemCore.sendATCommand("AT+CGNSSPWR=0", response, 500);
        m_gpsCoreReady = false;
        m_location.hasFix = false;
        logger.info("GNSS Subsystem: Core satellite engine powered OFF");
    }
}

void GNSSManager::update()
{
    if (!m_active || !lteModemCore.isPoweredOn()) return;

    if (!m_gpsCoreReady && lteModemCore.isPoweredOn())
    {
        setPower(true);
    }

    unsigned long now = millis();
    // Safely reads the global interval constraint defined inside your master Config.h profiles
    if (now - m_lastParserTick >= POSITION_INTERVAL_MS)
    {
        m_lastParserTick = now;
        parseNMEATelemetry();
    }
}

void GNSSManager::parseNMEATelemetry()
{
    String response;
    
    Serial.println(F("[POLL] Requesting Periodic Satellite Telemetry..."));
    if (!lteModemCore.sendATCommand("AT+CGNSSINFO", response, 500)) return;

    int colonIdx = response.indexOf(":");
    if (colonIdx == -1) return;
    
    String cleanString = response.substring(colonIdx + 1);
    cleanString.trim();

    if (cleanString.length() == 0 || cleanString.startsWith(",0,") || cleanString.startsWith(","))
    {
        evaluateDropoutState();
        return;
    }

    int separators[15] = {0};
    int commaCount = 0;
    for (int i = 0; i < (int)cleanString.length() && commaCount < 14; i++)
    {
        if (cleanString[i] == ',')
        {
            separators[commaCount++] = i;
        }
    }

    if (commaCount < 13) return;

    int fixMode = cleanString.substring(0, separators[0]).toInt();
    bool softwareFixValidation = (fixMode == 2 || fixMode == 3);

    if (!softwareFixValidation)
    {
        evaluateDropoutState();
        return;
    }

    m_location.hasFix = true;
    m_dropoutCounter = 0;

    String rawLat = cleanString.substring(separators[4] + 1, separators[5]);
    String latDir = cleanString.substring(separators[5] + 1, separators[6]);
    String rawLon = cleanString.substring(separators[6] + 1, separators[7]);
    String lonDir = cleanString.substring(separators[7] + 1, separators[8]);
    String rawSpeed = cleanString.substring(separators[11] + 1, separators[12]);

    m_location.latitude = rawLat.toDouble();
    if (latDir.equalsIgnoreCase("S")) m_location.latitude *= -1.0;

    m_location.longitude = rawLon.toDouble();
    if (lonDir.equalsIgnoreCase("W")) m_location.longitude *= -1.0;

    m_location.speedKnots = rawSpeed.toFloat() * 0.539957f;

    m_lastValidLat = m_location.latitude;
    m_lastValidLon = m_location.longitude;
    m_lastValidSpeed = m_location.speedKnots;

    String logMsg = "FIX OK | Latitude: " + String(m_location.latitude, 6) + " | Longitude: " + String(m_location.longitude, 6) + " | Speed: " + String(m_location.speedKnots * 1.852f, 1) + " km/h";
    logger.info("GNSS Subsystem: " + logMsg);
}

void GNSSManager::evaluateDropoutState()
{
    if (m_lastValidLat != 0.0 && m_dropoutCounter < 3)
    {
        m_dropoutCounter++;
        m_location.hasFix = true;
        m_location.latitude = m_lastValidLat;
        m_location.longitude = m_lastValidLon;
        m_location.speedKnots = m_lastValidSpeed;
        logger.warn("GNSS Reliability Guard: Satellite droop detected. Using flywheel settle cache data.");
    }
    else
    {
        m_location.hasFix = false;
        logger.info("GNSS Subsystem: Searching for satellites... (No Fix Yet)");
    }
}

R15Modem::SpatialData GNSSManager::getCoords() const { return m_location; }
