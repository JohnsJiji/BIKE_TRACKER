
#ifndef WIFI_SCANNER_H
#define WIFI_SCANNER_H

#include <Arduino.h>
#include <WiFi.h>

#include "WiFiTypes.h"

//==================================================
// Configuration
//==================================================

static constexpr uint8_t WIFI_SCANNER_MAX_RESULTS = 30;

//==================================================
// Scan State
//==================================================

enum class WiFiScanState : uint8_t
{
    IDLE = 0,
    RUNNING,
    COMPLETE,
    FAILED
};

//==================================================
// WiFi Scanner
//==================================================

class WiFiScanner
{
public:

    WiFiScanner();

    //==================================================
    // Core
    //==================================================

    bool begin();

    void update();

    //==================================================
    // Scan Control
    //==================================================

    bool startScan();

    void cancelScan();

    //==================================================
    // State
    //==================================================

    bool isScanning() const;

    bool isComplete() const;

    bool hasResults() const;

    WiFiScanState getState() const;

    //==================================================
    // Results
    //==================================================

    uint8_t getResultCount() const;

    bool getResult(
        uint8_t index,
        R15Network::ScanResult &result
    ) const;

    const R15Network::ScanResult *getResults() const;

    //==================================================
    // Clear
    //==================================================

    void clearResults();

    // Compatibility alias
    void clear();

private:

    //==================================================
    // Internal
    //==================================================

    void processResults(int16_t count);

    R15Network::Security getSecurityType(
        wifi_auth_mode_t encryption
    ) const;

private:

    bool initialized;
    bool scanning;
    bool complete;

    int16_t scanResultCount;

    WiFiScanState state;

    R15Network::ScanResult results[
        WIFI_SCANNER_MAX_RESULTS
    ];
};

//==================================================
// Global Instance
//==================================================

extern WiFiScanner wifiScanner;

#endif