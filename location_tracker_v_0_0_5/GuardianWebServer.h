/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Guardian Web Server Header Profile
Version : 0.6.6
Board   : Waveshare ESP32-S3 SIM7670G LTE V2
--------------------------------------------------
*/

#ifndef GUARDIAN_WEB_SERVER_H
#define GUARDIAN_WEB_SERVER_H

#include <Arduino.h>
#include <WebServer.h>
#include "WiFiTypes.h"

class GuardianWebServer
{
public:
    GuardianWebServer();

    bool begin();
    void update();
    void stop();
    bool isRunning() const;

private:
    // Core Platform HTTP Handlers
    void handleRoot();
    void handleWiFi();
    void handleWiFiSave();
    void handleWiFiClear();
    void handleStatus();
    void handleNotFound();
    
    // Integrated Diagnostic Terminal View Handlers
    void handleLogsView();
    void handleApiLogsRam();

    // Standalone SD Trip Tracker Record Handlers
    void handleTripsPage();
    void handleApiTripsList();
    void handleApiTripDelete();

    // Data Mapping Translators & Form Encoders
    String getModeString(R15Network::Mode mode) const;
    String getStateString(R15Network::State state) const;
    String htmlEscape(const String& input) const;
    String jsonEscape(const String& input) const;

private:
    WebServer server;
    bool running;
};

// Global external singleton instance visible across all tabs
extern GuardianWebServer guardianWebServer;

#endif // GUARDIAN_WEB_SERVER_H
