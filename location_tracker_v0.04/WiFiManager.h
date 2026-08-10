
#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>

#include "WiFiTypes.h"
#include "WiFiStorage.h"
#include "StationManager.h"
#include "APManager.h"
#include "WiFiScanner.h"

class WiFiManager
{
public:

    WiFiManager();

    //==================================================
    // Core
    //==================================================

    bool begin();

    void update();

    void stop();


    //==================================================
    // Station
    //==================================================

    bool connect();

    bool connect(
        const String &ssid,
        const String &password
    );

    void disconnect();

    bool isConnected() const;


    //==================================================
    // Access Point
    //==================================================

    bool startAP();

    bool startAP(
        const String &ssid,
        const String &password
    );

    void stopAP();

    bool isAPRunning() const;


    //==================================================
    // WiFi Scanner
    //==================================================

    bool startScan();

    void cancelScan();

    bool isScanning() const;

    bool isScanComplete() const;

    bool hasScanResults() const;

    WiFiScanState getScanState() const;

    uint8_t getScanResultCount() const;

    bool getScanResult(
        uint8_t index,
        R15Network::ScanResult &result
    ) const;

    const R15Network::ScanResult *
    getScanResults() const;

    void clearScanResults();


    //==================================================
    // Combined Status
    //==================================================

    R15Network::Status getStatus() const;

    R15Network::Mode getMode() const;

    R15Network::State getState() const;


private:

    //==================================================
    // Internal
    //==================================================

    void updateStatus();


private:

    bool ready;

    R15Network::Status status;
};


//==================================================
// Global Instance
//==================================================

extern WiFiManager wifiManager;

#endif

