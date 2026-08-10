
#include "WiFiScanner.h"
#include "Logger.h"

//==================================================
// Global Instance
//==================================================

WiFiScanner wifiScanner;

//==================================================
// Constructor
//==================================================

WiFiScanner::WiFiScanner()
    : initialized(false),
      scanning(false),
      complete(false),
      scanResultCount(0),
      state(WiFiScanState::IDLE)
{
    for (uint8_t i = 0; i < WIFI_SCANNER_MAX_RESULTS; i++)
    {
        results[i] = R15Network::ScanResult();
    }
}

//==================================================
// Begin
//==================================================

bool WiFiScanner::begin()
{
    if (initialized)
    {
        return true;
    }

    logger.info("WiFi Scanner: begin");

    clearResults();

    initialized = true;
    scanning = false;
    complete = false;
    state = WiFiScanState::IDLE;

    logger.info("WiFi Scanner: ready");

    return true;
}

//==================================================
// Update
//==================================================

void WiFiScanner::update()
{
    if (!initialized)
    {
        return;
    }

    if (!scanning)
    {
        return;
    }

    int16_t result = WiFi.scanComplete();

    //--------------------------------------------------
    // Scan still running
    //--------------------------------------------------

    if (result == WIFI_SCAN_RUNNING)
    {
        return;
    }

    //--------------------------------------------------
    // Scan failed
    //--------------------------------------------------

    if (result < 0)
    {
        scanning = false;
        complete = false;
        scanResultCount = 0;
        state = WiFiScanState::FAILED;

        logger.warn(
            "WiFi Scanner: scan failed"
        );

        return;
    }

    //--------------------------------------------------
    // Scan completed
    //--------------------------------------------------

    scanResultCount = result;

    processResults();

    WiFi.scanDelete();

    scanning = false;
    complete = true;
    state = WiFiScanState::COMPLETE;

    logger.info(
        "WiFi Scanner: scan complete"
    );

    char message[64];

    snprintf(
        message,
        sizeof(message),
        "WiFi Scanner results: %d",
        scanResultCount
    );

    logger.info(message);
}

//==================================================
// Start Scan
//==================================================

bool WiFiScanner::startScan()
{
    if (!initialized)
    {
        return false;
    }

    //--------------------------------------------------
    // Do not start another scan while running
    //--------------------------------------------------

    if (scanning)
    {
        logger.warn(
            "WiFi Scanner: scan already running"
        );

        return false;
    }

    //--------------------------------------------------
    // Clear previous results
    //--------------------------------------------------

    clearResults();

    //--------------------------------------------------
    // Check WiFi mode
    //--------------------------------------------------

    wifi_mode_t mode = WiFi.getMode();

    if (mode == WIFI_OFF)
    {
        logger.warn(
            "WiFi Scanner: WiFi is OFF"
        );

        state = WiFiScanState::FAILED;

        return false;
    }

    //--------------------------------------------------
    // AP+STA / STA scan
    //--------------------------------------------------

    logger.info(
        "WiFi Scanner: starting scan"
    );

    //--------------------------------------------------
    // Start asynchronous scan
    //
    // async = true
    // show_hidden = true
    //--------------------------------------------------

    int16_t result = WiFi.scanNetworks(
        true,
        true
    );

    if (result == WIFI_SCAN_FAILED)
    {
        scanning = false;
        complete = false;
        state = WiFiScanState::FAILED;

        logger.warn(
            "WiFi Scanner: failed to start scan"
        );

        return false;
    }

    //--------------------------------------------------
    // Scan started
    //--------------------------------------------------

    scanning = true;
    complete = false;
    state = WiFiScanState::RUNNING;

    logger.info(
        "WiFi Scanner: scan started"
    );

    return true;
}

//==================================================
// Cancel Scan
//==================================================

void WiFiScanner::cancelScan()
{
    if (!initialized)
    {
        return;
    }

    if (!scanning)
    {
        return;
    }

    WiFi.scanDelete();

    scanning = false;
    complete = false;
    scanResultCount = 0;

    state = WiFiScanState::IDLE;

    logger.info(
        "WiFi Scanner: scan cancelled"
    );
}

//==================================================
// Process Results
//==================================================

void WiFiScanner::processResults()
{
    //--------------------------------------------------
    // Protect result count
    //--------------------------------------------------

    if (scanResultCount < 0)
    {
        scanResultCount = 0;
    }

    if (scanResultCount > WIFI_SCANNER_MAX_RESULTS)
    {
        scanResultCount =
            WIFI_SCANNER_MAX_RESULTS;
    }

    //--------------------------------------------------
    // Copy results
    //--------------------------------------------------

    for (int16_t i = 0;
         i < scanResultCount;
         i++)
    {
        R15Network::ScanResult &result =
            results[i];

        result.ssid =
            WiFi.SSID(i);

        result.rssi =
            WiFi.RSSI(i);

        result.channel =
            WiFi.channel(i);

        result.hidden =
            result.ssid.length() == 0;

        result.security =
            getSecurityType(
                WiFi.encryptionType(i)
            );
    }

    //--------------------------------------------------
    // Clear unused entries
    //--------------------------------------------------

    for (int16_t i = scanResultCount;
         i < WIFI_SCANNER_MAX_RESULTS;
         i++)
    {
        results[i] =
            R15Network::ScanResult();
    }
}

//==================================================
// Security Type
//==================================================

R15Network::Security
WiFiScanner::getSecurityType(
    wifi_auth_mode_t encryption
) const
{
    switch (encryption)
    {
        case WIFI_AUTH_OPEN:
            return R15Network::Security::OPEN;

        case WIFI_AUTH_WEP:
            return R15Network::Security::WEP;

        case WIFI_AUTH_WPA_PSK:
            return R15Network::Security::WPA;

        case WIFI_AUTH_WPA2_PSK:
        case WIFI_AUTH_WPA_WPA2_PSK:
            return R15Network::Security::WPA2;

        case WIFI_AUTH_WPA3_PSK:
        case WIFI_AUTH_WPA2_WPA3_PSK:
            return R15Network::Security::WPA3;

        default:
            return R15Network::Security::UNKNOWN;
    }
}

//==================================================
// Is Scanning
//==================================================

bool WiFiScanner::isScanning() const
{
    return scanning;
}

//==================================================
// Is Complete
//==================================================

bool WiFiScanner::isComplete() const
{
    return complete &&
           state == WiFiScanState::COMPLETE;
}

//==================================================
// Has Results
//==================================================

bool WiFiScanner::hasResults() const
{
    return scanResultCount > 0;
}

//==================================================
// Get State
//==================================================

WiFiScanState
WiFiScanner::getState() const
{
    return state;
}

//==================================================
// Get Result Count
//==================================================

uint8_t WiFiScanner::getResultCount() const
{
    if (scanResultCount <= 0)
    {
        return 0;
    }

    if (scanResultCount >
        WIFI_SCANNER_MAX_RESULTS)
    {
        return WIFI_SCANNER_MAX_RESULTS;
    }

    return static_cast<uint8_t>(
        scanResultCount
    );
}

//==================================================
// Get Result
//==================================================

bool WiFiScanner::getResult(
    uint8_t index,
    R15Network::ScanResult &result
) const
{
    if (index >= getResultCount())
    {
        return false;
    }

    result = results[index];

    return true;
}

//==================================================
// Get Results
//==================================================

const R15Network::ScanResult *
WiFiScanner::getResults() const
{
    return results;
}

//==================================================
// Clear Results
//==================================================

void WiFiScanner::clearResults()
{
    //--------------------------------------------------
    // Cancel active scan first
    //--------------------------------------------------

    if (scanning)
    {
        WiFi.scanDelete();

        scanning = false;
    }

    //--------------------------------------------------
    // Delete ESP32 scan buffer
    //--------------------------------------------------

    WiFi.scanDelete();

    //--------------------------------------------------
    // Clear application results
    //--------------------------------------------------

    for (uint8_t i = 0;
         i < WIFI_SCANNER_MAX_RESULTS;
         i++)
    {
        results[i] =
            R15Network::ScanResult();
    }

    scanResultCount = 0;
    complete = false;
    state = WiFiScanState::IDLE;
}

//==================================================
// Clear
//==================================================

void WiFiScanner::clear()
{
    clearResults();
}