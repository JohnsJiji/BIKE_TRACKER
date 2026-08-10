/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Station Manager
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
License : MIT
--------------------------------------------------
*/

#include "StationManager.h"

#include <esp_wifi.h>

#include "WiFiEvents.h"

StationManager stationManager;


//==================================================
// Constructor
//==================================================

StationManager::StationManager()
    : connectStart(0),
      lastReconnect(0),
      reconnectEnabled(true),
      ready(false)
{
}


//==================================================
// Begin
//==================================================

bool StationManager::begin()
{
    if (ready)
        return true;

    WiFi.mode(WIFI_AP_STA);

    String hostname = wifiStorage.loadHostname();

    if (hostname.isEmpty())
        hostname = DEFAULT_HOSTNAME;

    WiFi.setHostname(hostname.c_str());

    info = R15Network::StationInfo();

    info.hostname = hostname;
    info.mac = WiFi.macAddress();
    info.status = WL_DISCONNECTED;
    info.state = R15Network::State::IDLE;
    info.channel = getRadioChannel();

    connectStart = 0;
    lastReconnect = millis();
    reconnectEnabled = true;

    ready = true;

    logger.info("Station Manager: ready");

    return true;
}


//==================================================
// Update
//==================================================

void StationManager::update()
{
    if (!ready)
        return;

    const uint32_t now = millis();

    const wl_status_t current = WiFi.status();

    info.status = current;


    //==================================================
    // 1. WiFi DISCONNECTED event
    //==================================================

    if (wifiEvents.stationDisconnected())
    {
        logger.warn("WiFi: station disconnected");

        info.connected = false;

        info.state = R15Network::State::DISCONNECTED;

        info.status = WL_DISCONNECTED;

        connectStart = 0;

        clearConnectionInformation();

        lastReconnect = now;

        wifiEvents.clearTransientFlags();
    }


    //==================================================
    // 2. WiFi GOT IP event
    //==================================================

    if (wifiEvents.stationGotIP())
    {
        if (current == WL_CONNECTED)
        {
            if (!info.connected)
            {
                logger.info(
                    "WiFi: connection confirmed by event"
                );
            }

            info.connected = true;

            info.state = R15Network::State::CONNECTED;

            info.status = WL_CONNECTED;

            connectStart = 0;

            updateInformation();

            wifiEvents.clearTransientFlags();

            return;
        }
    }


    //==================================================
    // 3. Normal connected watchdog
    //==================================================

    if (current == WL_CONNECTED)
    {
        if (!info.connected)
        {
            logger.info("WiFi connected");
        }

        info.connected = true;

        info.state = R15Network::State::CONNECTED;

        info.status = WL_CONNECTED;

        connectStart = 0;

        updateInformation();

        /*
         * If a stale disconnect flag survived until here,
         * remove it because the physical connection is now
         * confirmed.
         */

        wifiEvents.clearTransientFlags();

        return;
    }


    //==================================================
    // 4. Connection attempt in progress
    //==================================================

    if (connectStart != 0)
    {
        const uint32_t elapsed =
            now - connectStart;

        if (elapsed >=
            R15Network::DEFAULT_CONNECT_TIMEOUT_MS)
        {
            logger.warn(
                "WiFi connection timeout"
            );

            WiFi.disconnect(false, false);

            connectStart = 0;

            info.connected = false;

            info.state = R15Network::State::FAILED;

            info.status = WL_DISCONNECTED;

            clearConnectionInformation();

            lastReconnect = now;

            wifiEvents.clearTransientFlags();
        }
        else
        {
            info.connected = false;

            info.state = R15Network::State::CONNECTING;
        }

        return;
    }


    //==================================================
    // 5. Already disconnected
    //==================================================

    if (info.connected)
    {
        logger.warn("WiFi disconnected");
    }

    info.connected = false;

    info.state = R15Network::State::DISCONNECTED;

    info.status = current;

    clearConnectionInformation();


    //==================================================
    // 6. Automatic reconnect
    //==================================================

    if (!reconnectEnabled)
        return;

    if (!wifiStorage.hasCredentials())
        return;

    if ((now - lastReconnect) <
        R15Network::DEFAULT_RECONNECT_INTERVAL_MS)
    {
        return;
    }


    //==================================================
    // 7. Load stored credentials
    //==================================================

    R15Network::Credentials credentials;

    if (!wifiStorage.loadCredentials(credentials))
    {
        logger.warn(
            "WiFi reconnect: failed to load credentials"
        );

        lastReconnect = now;

        return;
    }

    if (credentials.ssid.isEmpty())
    {
        logger.warn(
            "WiFi reconnect: empty SSID"
        );

        lastReconnect = now;

        return;
    }


    //==================================================
    // 8. Start reconnect
    //==================================================

    lastReconnect = now;

    info.state = R15Network::State::RECONNECTING;

    connect(
        credentials.ssid,
        credentials.password
    );
}


//==================================================
// Connect using stored credentials
//==================================================

bool StationManager::connect()
{
    if (!ready)
        return false;

    R15Network::Credentials credentials;

    if (!wifiStorage.loadCredentials(credentials) ||
        credentials.ssid.isEmpty())
    {
        logger.warn(
            "No WiFi credentials stored"
        );

        return false;
    }

    return connect(
        credentials.ssid,
        credentials.password
    );
}


//==================================================
// Connect
//==================================================

bool StationManager::connect(
    const String& ssid,
    const String& passwordValue
)
{
    if (!ready)
        return false;

    if (ssid.isEmpty())
        return false;

    if (connectStart != 0)
        return false;

    if (WiFi.status() == WL_CONNECTED)
    {
        updateInformation();

        return true;
    }


    //==================================================
    // Preserve AP + STA operation
    //==================================================

    WiFi.mode(WIFI_AP_STA);

    WiFi.begin(
        ssid.c_str(),
        passwordValue.c_str()
    );


    //==================================================
    // Update state
    //==================================================

    password = passwordValue;

    info.ssid = ssid;

    info.connected = false;

    info.state = R15Network::State::CONNECTING;

    info.status = WL_IDLE_STATUS;

    clearConnectionInformation();

    /*
     * clearConnectionInformation() doesn't clear SSID,
     * so the requested SSID remains available.
     */

    info.ssid = ssid;

    connectStart = millis();

    reconnectEnabled = true;

    logger.info(
        "Connecting to " + ssid
    );

    return true;
}


//==================================================
// Disconnect
//==================================================

void StationManager::disconnect()
{
    reconnectEnabled = false;

    connectStart = 0;

    WiFi.disconnect(false, false);

    info.connected = false;

    info.state = R15Network::State::DISCONNECTED;

    info.status = WL_DISCONNECTED;

    clearConnectionInformation();

    wifiEvents.clearTransientFlags();
}


//==================================================
// Status
//==================================================

bool StationManager::isConnected() const
{
    return info.connected;
}


bool StationManager::isConnecting() const
{
    return (
        connectStart != 0 &&
        !info.connected
    );
}


R15Network::State StationManager::getState() const
{
    return info.state;
}


//==================================================
// Information getters
//==================================================

String StationManager::getSSID() const
{
    return info.ssid;
}


String StationManager::getHostname() const
{
    return info.hostname;
}


String StationManager::getIP() const
{
    return info.ip;
}


String StationManager::getGateway() const
{
    return info.gateway;
}


String StationManager::getDNS() const
{
    return info.dns;
}


String StationManager::getMAC() const
{
    return info.mac;
}


int32_t StationManager::getRSSI() const
{
    return info.rssi;
}


uint8_t StationManager::getChannel() const
{
    return info.channel;
}


R15Network::StationInfo StationManager::getInfo() const
{
    return info;
}


//==================================================
// Update connection information
//==================================================

void StationManager::updateInformation()
{
    if (WiFi.status() != WL_CONNECTED)
        return;

    info.connected = true;

    info.state = R15Network::State::CONNECTED;

    info.status = WL_CONNECTED;

    info.ssid = WiFi.SSID();


    const char* hostname =
        WiFi.getHostname();

    if (hostname != nullptr)
    {
        info.hostname = hostname;
    }


    info.ip =
        WiFi.localIP().toString();

    info.gateway =
        WiFi.gatewayIP().toString();

    info.subnet =
        WiFi.subnetMask().toString();

    info.dns =
        WiFi.dnsIP().toString();

    info.mac =
        WiFi.macAddress();

    info.rssi =
        WiFi.RSSI();

    info.channel =
        getRadioChannel();
}


//==================================================
// Get actual WiFi radio channel
//==================================================

uint8_t StationManager::getRadioChannel() const
{
    uint8_t primary = 0;

    wifi_second_chan_t secondary =
        WIFI_SECOND_CHAN_NONE;

    const esp_err_t result =
        esp_wifi_get_channel(
            &primary,
            &secondary
        );

    if (result == ESP_OK)
        return primary;

    return 0;
}


//==================================================
// Clear connection-specific information
//==================================================

void StationManager::clearConnectionInformation()
{
    info.ip = "";

    info.gateway = "";

    info.subnet = "";

    info.dns = "";

    info.rssi = 0;

    info.channel = getRadioChannel();
}