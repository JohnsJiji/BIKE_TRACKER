/*
--------------------------------------------------
R15 Guardian Firmware

Module : Telemetry Analyzer
Version: 0.3.0

Responsibilities:
- GPS speed processing
- Acceleration calculation
- Vehicle state machine
- Anti-theft geofence
- Last-location SD backup
- CircuitDigest GeoLinker transmission
--------------------------------------------------
*/

#include "TelemetryAnalyzer.h"

#include <math.h>
#include <WiFi.h>


TelemetryAnalyzer telemetryAnalyzer;


//==================================================
// CONSTRUCTOR
//==================================================

TelemetryAnalyzer::TelemetryAnalyzer()
{
    m_initialized = false;

    m_isArmed = false;

    m_lastSpeedKmh = 0.0f;

    m_lastSampleTime = 0;

    m_lastFileWriteTime = 0;

    m_lastCloudTransmission = 0;
}


//==================================================
// BEGIN
//==================================================

bool TelemetryAnalyzer::begin()
{
    logger.info(
        "Telemetry Analyzer: Initializing Phase 1 GPS algorithm matrix"
    );


    //--------------------------------------------------
    // Load previous location
    //--------------------------------------------------

    double savedLat = 0.0;

    double savedLon = 0.0;


    if (loadLastLocation(
            savedLat,
            savedLon))
    {
        logger.info(
            "Telemetry Analyzer: Loaded last location fallback: " +
            String(savedLat, 6) +
            "," +
            String(savedLon, 6)
        );
    }


    //--------------------------------------------------
    // Initialize timers
    //--------------------------------------------------

    unsigned long now = millis();

    m_lastSampleTime = now;

    m_lastFileWriteTime = now;

    /*
     * Start cloud timer from boot.
     *
     * This prevents an immediate HTTP request before
     * the GNSS subsystem has had time to acquire a fix.
     */

    m_lastCloudTransmission = now;


    //--------------------------------------------------
    // Initialize metrics
    //--------------------------------------------------

    m_metrics.speedKmh = 0.0f;

    m_metrics.accelerationG = 0.0f;

    m_metrics.state =
        R15Analytics::BikeState::PARKED;

    m_metrics.anchorLat = 0.0;

    m_metrics.anchorLon = 0.0;


    //--------------------------------------------------
    // Mark initialized
    //--------------------------------------------------

    m_initialized = true;


    //--------------------------------------------------
    // Arm anti-theft
    //--------------------------------------------------

    armAntiTheft();


    return true;
}


//==================================================
// UPDATE
//==================================================

void TelemetryAnalyzer::update()
{
    if (!m_initialized)
    {
        return;
    }


    //--------------------------------------------------
    // Get current GNSS data
    //--------------------------------------------------

    R15Modem::SpatialData currentGPS =
        gnssManager.getCoords();


    unsigned long now = millis();


    //--------------------------------------------------
    // Calculate time delta
    //--------------------------------------------------

    float dt =
        (float)(now - m_lastSampleTime) /
        1000.0f;


    //--------------------------------------------------
    // No GPS fix
    //--------------------------------------------------

    if (!currentGPS.hasFix)
    {
        return;
    }


    //--------------------------------------------------
    // Prevent invalid acceleration calculation
    //--------------------------------------------------

    if (dt <= 0.1f)
    {
        return;
    }


    m_lastSampleTime = now;


    //==================================================
    // 1. SPEED
    //==================================================

    m_metrics.speedKmh =
        currentGPS.speedKnots * 1.852f;


    //==================================================
    // 2. ACCELERATION
    //==================================================

    float deltaSpeedMs =
        (m_metrics.speedKmh - m_lastSpeedKmh) /
        3.6f;


    float accelMs2 =
        deltaSpeedMs / dt;


    m_metrics.accelerationG =
        accelMs2 / 9.80665f;


    m_lastSpeedKmh =
        m_metrics.speedKmh;


    //==================================================
    // 3. TELEMETRY DEBUG OUTPUT
    //==================================================

    static unsigned long lastTracePrint = 0;


    if (now - lastTracePrint >= 2000)
    {
        lastTracePrint = now;


        Serial.print(
            F("[ANALYZER] Speed: ")
        );

        Serial.print(
            m_metrics.speedKmh,
            1
        );


        Serial.print(
            F(" km/h | Calculated G-Force: ")
        );


        Serial.print(
            m_metrics.accelerationG,
            3
        );


        Serial.println(
            F(" G")
        );
    }


    //==================================================
    // 4. ANTI-THEFT GEOFENCE
    //==================================================

    if (
        m_isArmed &&
        m_metrics.anchorLat != 0.0
    )
    {
        float driftDistanceMeters =
            calculateDistance(
                currentGPS.latitude,
                currentGPS.longitude,
                m_metrics.anchorLat,
                m_metrics.anchorLon
            );


        if (driftDistanceMeters > 15.0f)
        {
            m_metrics.state =
                R15Analytics::BikeState::THEFT_ALARM;


            logger.error(
                "ANTI-THEFT ALERT: Vehicle displacement geofence breach detected!"
            );
        }
    }


    //==================================================
    // 5. VEHICLE STATE MACHINE
    //==================================================

    if (
        m_metrics.state !=
        R15Analytics::BikeState::THEFT_ALARM
    )
    {

        //--------------------------------------------------
        // Parked / stationary
        //--------------------------------------------------

        if (m_metrics.speedKmh < 1.0f)
        {
            m_metrics.state =
                m_isArmed
                    ? R15Analytics::BikeState::PARKED
                    : R15Analytics::BikeState::STATIONARY_IDLE;
        }


        //--------------------------------------------------
        // Hard acceleration
        //--------------------------------------------------

        else if (
            m_metrics.accelerationG >= 0.25f
        )
        {
            m_metrics.state =
                R15Analytics::BikeState::HARD_ACCEL;


            logger.warn(
                "RIDING DYNAMICS: Hard Acceleration Event Triggered! (" +
                String(
                    m_metrics.accelerationG,
                    2
                ) +
                " G)"
            );
        }


        //--------------------------------------------------
        // Hard braking
        //--------------------------------------------------

        else if (
            m_metrics.accelerationG <= -0.45f
        )
        {
            m_metrics.state =
                R15Analytics::BikeState::HARD_BRAKE;


            logger.error(
                "SAFETY CRITERIA: Hard Braking / Sudden Stop Triggered! (" +
                String(
                    m_metrics.accelerationG,
                    2
                ) +
                " G)"
            );
        }


        //--------------------------------------------------
        // Normal riding
        //--------------------------------------------------

        else
        {
            m_metrics.state =
                R15Analytics::BikeState::RIDING_NORMAL;
        }
    }


    //==================================================
    // 6. SD LAST LOCATION BACKUP
    //==================================================

    if (
        now - m_lastFileWriteTime >=
        BACKUP_INTERVAL_MS
    )
    {
        m_lastFileWriteTime = now;


        saveLastLocation(
            currentGPS.latitude,
            currentGPS.longitude
        );
    }


    //==================================================
    // 7. CLOUD TRANSMISSION
    //==================================================

    if (
        now - m_lastCloudTransmission >=
        CLOUD_INTERVAL_MS
    )
    {
        m_lastCloudTransmission = now;


        transmitCloudLocation(
            currentGPS
        );
    }
}


//==================================================
// CLOUD TRANSMISSION
//==================================================

void TelemetryAnalyzer::transmitCloudLocation(
    const R15Modem::SpatialData &gps
)
{
    //--------------------------------------------------
    // Check Cloud Client
    //--------------------------------------------------

    if (!cloudAPIClient.isReady())
    {
        logger.warn(
            "Cloud: client not ready"
        );

        return;
    }


    //--------------------------------------------------
    // Check WiFi
    //--------------------------------------------------

    if (!cloudAPIClient.isWiFiAvailable())
    {
        logger.warn(
            "Cloud: WiFi unavailable"
        );

        return;
    }


    //--------------------------------------------------
    // Check GPS
    //--------------------------------------------------

    if (!gps.hasFix)
    {
        logger.warn(
            "Cloud: GPS fix unavailable"
        );

        return;
    }


    //--------------------------------------------------
    // Convert speed
    //--------------------------------------------------

    double speedKmh =
        gps.speedKnots * 1.852;


    //--------------------------------------------------
    // Telemetry values
    //--------------------------------------------------

    /*
     * These are temporary values until the actual
     * sensors are connected.
     */

    double altitude = 0.0;

    double heading = 0.0;

    int battery = 85;

    double temperature = 25.0;

    double humidity = 60.0;


    //--------------------------------------------------
    // WiFi RSSI
    //--------------------------------------------------

    int wifiRSSI =
        WiFi.RSSI();


    /*
     * GeoLinker examples use a signal strength
     * value rather than raw RSSI.

     * Convert approximately:
     *
     * -50 dBm -> ~100
     * -70 dBm -> ~67
     * -90 dBm -> ~33
     * -100 dBm -> ~0
     */

    int signalStrength =
        map(
            wifiRSSI,
            -100,
            -50,
            0,
            100
        );


    signalStrength =
        constrain(
            signalStrength,
            0,
            100
        );


    //--------------------------------------------------
    // Log upload
    //--------------------------------------------------

    logger.info(
        "Cloud: Uploading GPS location"
    );


    logger.info(
        "Cloud: Lat=" +
        String(gps.latitude, 6) +
        " Lon=" +
        String(gps.longitude, 6) +
        " Speed=" +
        String(speedKmh, 1) +
        " km/h"
    );


    //--------------------------------------------------
    // Send
    //--------------------------------------------------

    bool success =
        cloudAPIClient.sendLocation(
            gps.latitude,
            gps.longitude,
            speedKmh,
            altitude,
            heading,
            battery,
            temperature,
            humidity,
            signalStrength
        );


    //--------------------------------------------------
    // Result
    //--------------------------------------------------

    if (success)
    {
        logger.info(
            "Cloud: GPS location uploaded successfully"
        );
    }
    else
    {
        logger.warn(
            "Cloud: GPS upload failed"
        );
    }
}


//==================================================
// ARM ANTI-THEFT
//==================================================

void TelemetryAnalyzer::armAntiTheft()
{
    m_isArmed = true;


    R15Modem::SpatialData currentGPS =
        gnssManager.getCoords();


    if (currentGPS.hasFix)
    {
        m_metrics.anchorLat =
            currentGPS.latitude;


        m_metrics.anchorLon =
            currentGPS.longitude;


        logger.info(
            "Anti-Theft System: Armed. Geofence anchor set."
        );
    }
}


//==================================================
// DISARM ANTI-THEFT
//==================================================

void TelemetryAnalyzer::disarmAntiTheft()
{
    m_isArmed = false;


    m_metrics.anchorLat = 0.0;

    m_metrics.anchorLon = 0.0;


    if (
        m_metrics.state ==
        R15Analytics::BikeState::THEFT_ALARM
    )
    {
        m_metrics.state =
            R15Analytics::BikeState::STATIONARY_IDLE;
    }


    logger.info(
        "Anti-Theft System: Disarmed safely."
    );
}


//==================================================
// SAVE LAST LOCATION
//==================================================

void TelemetryAnalyzer::saveLastLocation(
    double lat,
    double lon
)
{
    File file =
        SD_MMC.open(
            "/config/last_loc.txt",
            FILE_WRITE
        );


    if (file)
    {
        file.print(
            String(lat, 6) +
            "," +
            String(lon, 6)
        );


        file.close();
    }
}


//==================================================
// LOAD LAST LOCATION
//==================================================

bool TelemetryAnalyzer::loadLastLocation(
    double &lat,
    double &lon
)
{
    if (
        !SD_MMC.exists(
            "/config/last_loc.txt"
        )
    )
    {
        return false;
    }


    File file =
        SD_MMC.open(
            "/config/last_loc.txt",
            FILE_READ
        );


    if (!file)
    {
        return false;
    }


    String content =
        file.readString();


    file.close();


    int commaIdx =
        content.indexOf(',');


    if (commaIdx == -1)
    {
        return false;
    }


    lat =
        content
            .substring(
                0,
                commaIdx
            )
            .toDouble();


    lon =
        content
            .substring(
                commaIdx + 1
            )
            .toDouble();


    return true;
}


//==================================================
// DISTANCE CALCULATION
//==================================================

float TelemetryAnalyzer::calculateDistance(
    double lat1,
    double lon1,
    double lat2,
    double lon2
)
{
    double dLat =
        (lat2 - lat1) *
        DEG_TO_RAD;


    double dLon =
        (lon2 - lon1) *
        DEG_TO_RAD;


    double a =
        sin(dLat / 2.0) *
        sin(dLat / 2.0)
        +
        cos(
            lat1 *
            DEG_TO_RAD
        )
        *
        cos(
            lat2 *
            DEG_TO_RAD
        )
        *
        sin(dLon / 2.0)
        *
        sin(dLon / 2.0);


    return
        6371000.0f *
        (
            2.0 *
            atan2(
                sqrt(a),
                sqrt(1.0 - a)
            )
        );
}


//==================================================
// GET METRICS
//==================================================

R15Analytics::VehicleMetrics
TelemetryAnalyzer::getMetrics() const
{
    return m_metrics;
}