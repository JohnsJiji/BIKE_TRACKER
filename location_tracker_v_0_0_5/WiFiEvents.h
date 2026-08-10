/*
--------------------------------------------------
R15 Guardian Firmware
Module  : WiFi Events
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
License : MIT
--------------------------------------------------
*/

#ifndef WIFI_EVENTS_H
#define WIFI_EVENTS_H

#include <Arduino.h>
#include <WiFi.h>

class WiFiEvents
{
public:

    WiFiEvents();

    //==================================================
    // Core
    //==================================================

    bool begin();
    void end();

    bool isReady() const;

    //==================================================
    // Station event flags
    //==================================================

    bool stationConnected() const;
    bool stationGotIP() const;
    bool stationDisconnected() const;

    //==================================================
    // AP event flags
    //==================================================

    bool apStarted() const;
    bool apStopped() const;

    //==================================================
    // Event counters
    //==================================================

    uint32_t stationConnectCount() const;
    uint32_t stationDisconnectCount() const;

    uint32_t apClientConnectCount() const;
    uint32_t apClientDisconnectCount() const;

    //==================================================
    // Event information
    //==================================================

    uint32_t lastEventMillis() const;
    arduino_event_id_t lastEvent() const;

    //==================================================
    // Clear consumed events
    //==================================================

    void clearTransientFlags();

private:

    //==================================================
    // Arduino WiFi callback
    //==================================================

    static void eventCallback(
        arduino_event_id_t event,
        arduino_event_info_t info
    );

    void handleEvent(
        arduino_event_id_t event,
        arduino_event_info_t info
    );

private:

    //==================================================
    // Callback instance
    //==================================================

    static WiFiEvents* instance;

    //==================================================
    // State
    //==================================================

    volatile bool ready;

    //==================================================
    // Station flags
    //==================================================

    volatile bool staConnectedFlag;
    volatile bool staGotIPFlag;
    volatile bool staDisconnectedFlag;

    //==================================================
    // AP flags
    //==================================================

    volatile bool apStartedFlag;
    volatile bool apStoppedFlag;

    //==================================================
    // Counters
    //==================================================

    volatile uint32_t staConnectCount;
    volatile uint32_t staDisconnectCount;

    volatile uint32_t apClientConnectCounter;
    volatile uint32_t apClientDisconnectCounter;

    //==================================================
    // Last event
    //==================================================

    volatile uint32_t eventTimestamp;
    volatile arduino_event_id_t lastEventId;
};

extern WiFiEvents wifiEvents;

#endif