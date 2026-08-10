/* R15 Guardian Firmware - WiFi Manager - v0.3.0 */
#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include "WiFiTypes.h"
#include "WiFiStorage.h"
#include "StationManager.h"
#include "APManager.h"
#include "WiFiScanner.h"
#include "WiFiEvents.h"

class WiFiManager {
public:
    WiFiManager();
    bool begin();
    void update();
    void stop();

    bool connect();
    bool connect(const String& ssid, const String& password);
    void disconnect();
    bool isConnected() const;

    bool startAP();
    bool startAP(const String& ssid, const String& password);
    void stopAP();
    bool isAPRunning() const;

    bool startScan();
    void cancelScan();
    bool isScanning() const;
    bool isScanComplete() const;
    bool hasScanResults() const;
    WiFiScanState getScanState() const;
    uint8_t getScanResultCount() const;
    bool getScanResult(uint8_t index, R15Network::ScanResult& result) const;
    const R15Network::ScanResult* getScanResults() const;
    void clearScanResults();

    R15Network::Status getStatus() const;
    R15Network::Mode getMode() const;
    R15Network::State getState() const;

    bool isReady() const;

    bool stationHasIP() const;

    uint32_t getStationConnectCount() const;

    uint32_t getStationDisconnectCount() const;

private:
    void updateStatus();
    bool ready;
    R15Network::Status status;
};

extern WiFiManager wifiManager;
#endif
