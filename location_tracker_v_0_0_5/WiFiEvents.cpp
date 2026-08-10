/*
--------------------------------------------------
R15 Guardian Firmware
Module  : WiFi Events
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
License : MIT
--------------------------------------------------
*/

#include "WiFiEvents.h"


//==================================================
// Global instance
//==================================================

WiFiEvents wifiEvents;


//==================================================
// Static callback instance
//==================================================

WiFiEvents* WiFiEvents::instance = nullptr;


//==================================================
// Constructor
//==================================================

WiFiEvents::WiFiEvents()
    : ready(false),

      staConnectedFlag(false),
      staGotIPFlag(false),
      staDisconnectedFlag(false),

      apStartedFlag(false),
      apStoppedFlag(false),

      staConnectCount(0),
      staDisconnectCount(0),

      apClientConnectCounter(0),
      apClientDisconnectCounter(0),

      eventTimestamp(0),

      lastEventId(ARDUINO_EVENT_MAX)
{
}


//==================================================
// Begin
//==================================================

bool WiFiEvents::begin()
{
    if (ready)
        return true;

    /*
     * Only one WiFiEvents instance should own
     * the Arduino WiFi callback.
     */

    if (instance != nullptr &&
        instance != this)
    {
        return false;
    }

    instance = this;

    WiFi.onEvent(
        WiFiEvents::eventCallback
    );

    ready = true;

    return true;
}


//==================================================
// End
//==================================================

void WiFiEvents::end()
{
    if (!ready)
        return;

    /*
     * We deliberately don't attempt to remove
     * the callback here.
     *
     * This keeps the implementation compatible
     * with the Arduino-ESP32 3.3.x event API.
     *
     * The callback becomes inert because ready
     * is set false.
     */

    ready = false;

    if (instance == this)
        instance = nullptr;
}


//==================================================
// Ready
//==================================================

bool WiFiEvents::isReady() const
{
    return ready;
}


//==================================================
// Station flags
//==================================================

bool WiFiEvents::stationConnected() const
{
    return staConnectedFlag;
}


bool WiFiEvents::stationGotIP() const
{
    return staGotIPFlag;
}


bool WiFiEvents::stationDisconnected() const
{
    return staDisconnectedFlag;
}


//==================================================
// AP flags
//==================================================

bool WiFiEvents::apStarted() const
{
    return apStartedFlag;
}


bool WiFiEvents::apStopped() const
{
    return apStoppedFlag;
}


//==================================================
// Counters
//==================================================

uint32_t WiFiEvents::stationConnectCount() const
{
    return staConnectCount;
}


uint32_t WiFiEvents::stationDisconnectCount() const
{
    return staDisconnectCount;
}


uint32_t WiFiEvents::apClientConnectCount() const
{
    return apClientConnectCounter;
}


uint32_t WiFiEvents::apClientDisconnectCount() const
{
    return apClientDisconnectCounter;
}


//==================================================
// Last event
//==================================================

uint32_t WiFiEvents::lastEventMillis() const
{
    return eventTimestamp;
}


arduino_event_id_t WiFiEvents::lastEvent() const
{
    return lastEventId;
}


//==================================================
// Clear transient flags
//==================================================

void WiFiEvents::clearTransientFlags()
{
    staConnectedFlag = false;
    staGotIPFlag = false;
    staDisconnectedFlag = false;

    apStartedFlag = false;
    apStoppedFlag = false;
}


//==================================================
// Static callback
//==================================================

void WiFiEvents::eventCallback(
    arduino_event_id_t event,
    arduino_event_info_t info
)
{
    if (instance == nullptr)
        return;

    instance->handleEvent(
        event,
        info
    );
}


//==================================================
// Event handler
//==================================================

void WiFiEvents::handleEvent(
    arduino_event_id_t event,
    arduino_event_info_t info
)
{
    /*
     * The callback must remain lightweight.
     *
     * Do not:
     * - connect WiFi
     * - disconnect WiFi
     * - access SD
     * - write logs
     * - perform long operations
     */

    (void)info;

    if (!ready)
        return;

    lastEventId = event;
    eventTimestamp = millis();


    switch (event)
    {
        //==================================================
        // STA connected to access point
        //==================================================

        case ARDUINO_EVENT_WIFI_STA_CONNECTED:

            staConnectedFlag = true;

            staDisconnectedFlag = false;

            staConnectCount++;

            break;


        //==================================================
        // STA received IP address
        //==================================================

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:

            staGotIPFlag = true;

            staDisconnectedFlag = false;

            break;


        //==================================================
        // STA disconnected
        //==================================================

        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:

            staDisconnectedFlag = true;

            staConnectedFlag = false;

            staGotIPFlag = false;

            staDisconnectCount++;

            break;


        //==================================================
        // STA lost IP
        //==================================================

        case ARDUINO_EVENT_WIFI_STA_LOST_IP:

            staGotIPFlag = false;

            break;


        //==================================================
        // AP started
        //==================================================

        case ARDUINO_EVENT_WIFI_AP_START:

            apStartedFlag = true;

            apStoppedFlag = false;

            break;


        //==================================================
        // AP stopped
        //==================================================

        case ARDUINO_EVENT_WIFI_AP_STOP:

            apStoppedFlag = true;

            apStartedFlag = false;

            break;


        //==================================================
        // AP client connected
        //==================================================

        case ARDUINO_EVENT_WIFI_AP_STACONNECTED:

            apClientConnectCounter++;

            break;


        //==================================================
        // AP client disconnected
        //==================================================

        case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:

            apClientDisconnectCounter++;

            break;


        //==================================================
        // Other events
        //==================================================

        default:

            break;
    }
}