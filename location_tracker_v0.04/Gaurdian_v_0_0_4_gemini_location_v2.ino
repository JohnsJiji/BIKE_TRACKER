/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Main Application Entry Point
Version : 0.6.5
--------------------------------------------------
*/

#include "Version.h"
#include "Config.h"
#include "PinConfig.h"
#include "SDManager.h"
#include "Logger.h"

// Subsystem Modules
#include "WiFiTypes.h"
#include "WiFiStorage.h"
#include "WiFiManager.h"
#include "WiFiScanner.h"
#include "GuardianWebServer.h"

// Decoupled Cellular & Position Subsystem Modules
#include "LTEModemCore.h"
#include "LTEDataManager.h"
#include "GNSSManager.h"
#include "TripManager.h"

// telemetry
#include "TelemetryAnalyzer.h"

// cloud
#include "CloudAPIClient.h"

void printBanner() {
    Serial.println();
    Serial.println(F("================================="));
    Serial.println(FW_NAME);
    Serial.print(F("Version : ")); Serial.println(FW_VERSION);
    Serial.print(F("Build   : ")); Serial.println(FW_BUILD);
    Serial.println(F("================================="));
}

void printWiFiStatus() {
    R15Network::Status status = wifiManager.getStatus();
    Serial.println();
    Serial.println(F("--------------------------------"));
    Serial.print(F("Mode: "));
    switch (status.mode) {
        case R15Network::Mode::NONE:         Serial.println(F("NONE")); break;
        case R15Network::Mode::ACCESS_POINT: Serial.println(F("ACCESS_POINT")); break;
        case R15Network::Mode::STATION:      Serial.println(F("STATION")); break;
        case R15Network::Mode::AP_STATION:   Serial.println(F("AP_STATION")); break;
    }
    Serial.print(F("State: "));
    switch (status.state) {
        case R15Network::State::IDLE:         Serial.println(F("IDLE")); break;
        case R15Network::State::STARTING:     Serial.println(F("STARTING")); break;
        case R15Network::State::CONNECTING:   Serial.println(F("CONNECTING")); break;
        case R15Network::State::CONNECTED:    Serial.println(F("CONNECTED")); break;
        case R15Network::State::DISCONNECTED: Serial.println(F("DISCONNECTED")); break;
        case R15Network::State::RECONNECTING: Serial.println(F("RECONNECTING")); break;
        case R15Network::State::FAILED:       Serial.println(F("FAILED")); break;
    }
    Serial.print(F("Connected: ")); Serial.println(status.station.connected ? F("YES") : F("NO"));
    Serial.print(F("SSID: "));      Serial.println(status.station.ssid);
    Serial.print(F("IP: "));        Serial.println(status.station.ip);
    Serial.print(F("AP Running: ")); Serial.println(status.accessPoint.running ? F("YES") : F("NO"));
}

void printScanResults() {
    if (!wifiScanner.isComplete()) return;
    Serial.println(F("\nWiFi Scan Results"));
    uint8_t count = wifiScanner.getResultCount();
    for (uint8_t i = 0; i < count; i++) {
        R15Network::ScanResult result;
        if (wifiScanner.getResult(i, result)) {
            Serial.print(F("#")); Serial.print(i + 1);
            Serial.print(F(" SSID: ")); Serial.println(result.ssid);
        }
    }
    wifiScanner.clearResults();
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Core boot and ignition initialization sequences
    lteModemCore.begin();
    delay(500);
    
    printBanner();
    sdManager.begin();
    logger.begin();
    logger.info("System Boot Initialization...");
    
    wifiStorage.begin();
    wifiManager.begin();
    wifiManager.startAP();
    wifiScanner.begin();
    guardianWebServer.begin();
    
    lteDataManager.begin();
    gnssManager.begin();
    tripManager.begin();

    telemetryAnalyzer.begin();

    cloudAPIClient.begin();
    
    logger.info("Core Framework Setup Complete");
}

void loop() {
    // Master execution worker update loops
    wifiManager.update();
    guardianWebServer.update();
    
    lteModemCore.update(); // Note: Removed bridgePassthrough line to resolve linker crash
    
    lteDataManager.update();
    gnssManager.update();
    tripManager.update();
    
    telemetryAnalyzer.update();

    cloudAPIClient.update();

    static bool scanStarted = false;
    if (!scanStarted && millis() >= 5000) {
        scanStarted = true;
        wifiScanner.startScan();
    }
    if (wifiScanner.isComplete()) {
        printScanResults();
    }
    
    static unsigned long lastStatus = 0;
    if (millis() - lastStatus >= 2000) {
        lastStatus = millis();
        printWiFiStatus();
    }
    
    delay(10);
}
