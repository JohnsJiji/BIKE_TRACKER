/*
 * ============================================================
 * R15 GUARDIAN / BIKE TRACKER
 * Firmware Version 0.3.0
 *
 * Main Application
 * ============================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

// ------------------------------------------------------------
// Core
// ------------------------------------------------------------

#include "Version.h"
#include "Config.h"
#include "PinConfig.h"
#include "SDManager.h"
#include "Logger.h"

// ------------------------------------------------------------
// WiFi
// ------------------------------------------------------------

#include "WiFiTypes.h"
#include "WiFiStorage.h"
#include "WiFiManager.h"
#include "WiFiScanner.h"
#include "GuardianWebServer.h"

// ------------------------------------------------------------
// Cellular / GNSS
// ------------------------------------------------------------

#include "LTEModemCore.h"
#include "LTEDataManager.h"
#include "GNSSManager.h"
#include "TripManager.h"

// ------------------------------------------------------------
// Telemetry
// ------------------------------------------------------------

#include "TelemetryAnalyzer.h"

// ------------------------------------------------------------
// Cloud
// ------------------------------------------------------------

#include "CloudAPIClient.h"


// ============================================================
// APPLICATION TIMERS
// ============================================================

static unsigned long g_lastStatusPrint = 0;
static unsigned long g_lastTimeCheck   = 0;
static unsigned long g_lastCloudCheck  = 0;

static bool g_scanStarted = false;
static bool g_cloudTimeReady = false;


// ============================================================
// FORWARD DECLARATIONS
// ============================================================

void printBanner();
void printWiFiStatus();
void printScanResults();
void configureNetworkTime();
bool systemTimeIsValid();


// ============================================================
// BANNER
// ============================================================

void printBanner()
{
    Serial.println();
    Serial.println(F("================================="));
    Serial.println(FW_NAME);

    Serial.print(F("Version : "));
    Serial.println(FW_VERSION);

    Serial.print(F("Build   : "));
    Serial.println(FW_BUILD);

    Serial.println(F("================================="));
}


// ============================================================
// WIFI STATUS
// ============================================================

void printWiFiStatus()
{
    R15Network::Status status = wifiManager.getStatus();

    Serial.println();
    Serial.println(F("--------------------------------"));

    // --------------------------------------------------------
    // Mode
    // --------------------------------------------------------

    Serial.print(F("Mode: "));

    switch (status.mode)
    {
        case R15Network::Mode::NONE:
            Serial.println(F("NONE"));
            break;

        case R15Network::Mode::ACCESS_POINT:
            Serial.println(F("ACCESS_POINT"));
            break;

        case R15Network::Mode::STATION:
            Serial.println(F("STATION"));
            break;

        case R15Network::Mode::AP_STATION:
            Serial.println(F("AP_STATION"));
            break;

        default:
            Serial.println(F("UNKNOWN"));
            break;
    }

    // --------------------------------------------------------
    // State
    // --------------------------------------------------------

    Serial.print(F("State: "));

    switch (status.state)
    {
        case R15Network::State::IDLE:
            Serial.println(F("IDLE"));
            break;

        case R15Network::State::STARTING:
            Serial.println(F("STARTING"));
            break;

        case R15Network::State::CONNECTING:
            Serial.println(F("CONNECTING"));
            break;

        case R15Network::State::CONNECTED:
            Serial.println(F("CONNECTED"));
            break;

        case R15Network::State::DISCONNECTED:
            Serial.println(F("DISCONNECTED"));
            break;

        case R15Network::State::RECONNECTING:
            Serial.println(F("RECONNECTING"));
            break;

        case R15Network::State::FAILED:
            Serial.println(F("FAILED"));
            break;

        default:
            Serial.println(F("UNKNOWN"));
            break;
    }

    // --------------------------------------------------------
    // Station
    // --------------------------------------------------------

    Serial.print(F("Connected: "));
    Serial.println(
        status.station.connected
            ? F("YES")
            : F("NO")
    );

    Serial.print(F("SSID: "));
    Serial.println(status.station.ssid);

    Serial.print(F("IP: "));
    Serial.println(status.station.ip);

    // --------------------------------------------------------
    // AP
    // --------------------------------------------------------

    Serial.print(F("AP Running: "));
    Serial.println(
        status.accessPoint.running
            ? F("YES")
            : F("NO")
    );

    Serial.print(F("Time Valid: "));
    Serial.println(
        g_cloudTimeReady
            ? F("YES")
            : F("NO")
    );
}


// ============================================================
// WIFI SCAN RESULTS
// ============================================================

void printScanResults()
{
    if (!wifiScanner.isComplete())
    {
        return;
    }

    Serial.println();
    Serial.println(F("WiFi Scan Results"));

    uint8_t count = wifiScanner.getResultCount();

    for (uint8_t i = 0; i < count; i++)
    {
        R15Network::ScanResult result;

        if (wifiScanner.getResult(i, result))
        {
            Serial.print(F("#"));
            Serial.print(i + 1);

            Serial.print(F(" SSID: "));
            Serial.println(result.ssid);
        }
    }

    wifiScanner.clearResults();
}


// ============================================================
// NETWORK TIME
// ============================================================

void configureNetworkTime()
{
    /*
     * India Standard Time
     *
     * UTC + 5:30
     *
     * 5 * 3600 + 30 * 60
     * = 19800 seconds
     */

    configTime(
        19800,
        0,
        "pool.ntp.org",
        "time.nist.gov"
    );

    logger.info(
        "System Time: NTP synchronization configured"
    );
}


// ============================================================
// CHECK SYSTEM TIME
// ============================================================

bool systemTimeIsValid()
{
    time_t now;

    time(&now);

    /*
     * Anything after 2024 is considered valid.
     *
     * This prevents CloudAPIClient from trying to upload
     * before NTP/GNSS/system time has become usable.
     */

    return (now > 1704067200);
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
    // --------------------------------------------------------
    // Serial
    // --------------------------------------------------------

    Serial.begin(115200);

    delay(1000);

    // --------------------------------------------------------
    // LTE CORE
    // --------------------------------------------------------

    /*
     * IMPORTANT:
     *
     * LTE core is initialized first because GNSS is physically
     * provided by the SIM7670G.
     */

    lteModemCore.begin();

    delay(500);

    // --------------------------------------------------------
    // Firmware banner
    // --------------------------------------------------------

    printBanner();

    // --------------------------------------------------------
    // SD
    // --------------------------------------------------------

    sdManager.begin();

    // --------------------------------------------------------
    // LOGGER
    // --------------------------------------------------------

    logger.begin();

    logger.info(
        "System Boot Initialization..."
    );

    // --------------------------------------------------------
    // WIFI STORAGE
    // --------------------------------------------------------

    wifiStorage.begin();

    Serial.println(
        F("[OK] WiFiStorage ready")
    );

    // --------------------------------------------------------
    // WIFI MANAGER
    // --------------------------------------------------------

    wifiManager.begin();

    // --------------------------------------------------------
    // ACCESS POINT
    // --------------------------------------------------------

    /*
     * Start the AP regardless of whether STA connection
     * succeeds.
     *
     * This guarantees local configuration access.
     */

    wifiManager.startAP();

    // --------------------------------------------------------
    // WIFI SCANNER
    // --------------------------------------------------------

    wifiScanner.begin();

    // --------------------------------------------------------
    // WEB SERVER
    // --------------------------------------------------------

    guardianWebServer.begin();

    Serial.println(
        F("[OK] WebServer started")
    );

    // --------------------------------------------------------
    // LTE DATA
    // --------------------------------------------------------

    lteDataManager.begin();

    // --------------------------------------------------------
    // GNSS
    // --------------------------------------------------------

    gnssManager.begin();

    // --------------------------------------------------------
    // TRIP MANAGER
    // --------------------------------------------------------

    tripManager.begin();

    // --------------------------------------------------------
    // SYSTEM TIME
    // --------------------------------------------------------

    /*
     * Configure NTP after WiFi has been started.
     *
     * We do NOT wait here.
     *
     * GNSS and the rest of the system can start immediately.
     */

    configureNetworkTime();
    

    // --------------------------------------------------------
    // TELEMETRY ANALYZER
    // --------------------------------------------------------

    telemetryAnalyzer.begin();

    // --------------------------------------------------------
    // CLOUD
    // --------------------------------------------------------

    cloudAPIClient.begin();

    // --------------------------------------------------------
    // INITIAL STATE
    // --------------------------------------------------------

    g_lastStatusPrint = millis();
    g_lastTimeCheck   = millis();
    g_lastCloudCheck  = millis();

    logger.info(
        "Core Framework Setup Complete"
    );
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
    // ========================================================
    // 1. WIFI
    // ========================================================

    wifiManager.update();


    // ========================================================
    // 2. WEB SERVER
    // ========================================================

    guardianWebServer.update();


    // ========================================================
    // 3. LTE MODEM CORE
    // ========================================================

    /*
     * Do not use bridgePassthrough() here.
     *
     * The modem core owns the UART and AT command processing.
     */

    lteModemCore.update();


    // ========================================================
    // 4. LTE DATA
    // ========================================================

    lteDataManager.update();


    // ========================================================
    // 5. GNSS
    // ========================================================

    gnssManager.update();


    // ========================================================
    // 6. TRIP MANAGER
    // ========================================================

    tripManager.update();


    // ========================================================
    // 7. TELEMETRY ANALYZER
    // ========================================================

    telemetryAnalyzer.update();


    // ========================================================
    // 8. SYSTEM TIME CHECK
    // ========================================================

    /*
     * Check NTP/system time periodically.
     *
     * This does not block the system.
     */

    unsigned long now = millis();

    if (now - g_lastTimeCheck >= 1000)
    {
        g_lastTimeCheck = now;

        bool valid = systemTimeIsValid();

        if (valid && !g_cloudTimeReady)
        {
            g_cloudTimeReady = true;

            logger.info(
                "System Time: NTP synchronization available"
            );
        }
    }


    // ========================================================
    // 9. CLOUD CLIENT
    // ========================================================

    /*
     * CloudAPIClient itself should decide whether a transmission
     * is due.
     *
     * It should NOT be called multiple times from different
     * places.
     */

    cloudAPIClient.update();


    // ========================================================
    // 10. WIFI SCANNER
    // ========================================================

    /*
     * Start the first scan only once.
     *
     * 5 seconds gives WiFi enough time to initialize and start
     * its station/AP state machines.
     */

    if (!g_scanStarted && millis() >= 5000)
    {
        g_scanStarted = true;

        logger.info(
            "WiFi Scanner: Starting initial scan"
        );

        wifiScanner.startScan();
    }


    // ========================================================
    // 11. PRINT SCAN RESULTS
    // ========================================================

    if (wifiScanner.isComplete())
    {
        printScanResults();
    }


    // ========================================================
    // 12. WIFI STATUS
    // ========================================================

    if (millis() - g_lastStatusPrint >= 2000)
    {
        g_lastStatusPrint = millis();

        printWiFiStatus();
    }


    // ========================================================
    // 13. SMALL COOPERATIVE DELAY
    // ========================================================

    delay(10);
}