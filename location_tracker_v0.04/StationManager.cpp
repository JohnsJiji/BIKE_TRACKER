
#include "StationManager.h"

#include <WiFi.h>
#include <esp_wifi.h>

//==================================================
// Global Instance
//==================================================

StationManager stationManager;


//==================================================
// Constructor
//==================================================

StationManager::StationManager()
{
    connectStart = 0;
    reconnectEnabled = true;

    info.connected = false;
    info.state = R15Network::State::IDLE;
    info.status = WL_DISCONNECTED;

    info.ssid = "";
    info.hostname = "";

    info.ip = "";
    info.gateway = "";
    info.subnet = "";
    info.dns = "";
    info.mac = "";

    info.rssi = 0;
    info.channel = 0;
}


//==================================================
// Begin
//==================================================

bool StationManager::begin()
{
    logger.info("Station Manager: begin");

    //--------------------------------------------------
    // AP + STA is mandatory.
    //
    // AP must remain alive while STA connects.
    //--------------------------------------------------

    WiFi.mode(WIFI_AP_STA);

    //--------------------------------------------------
    // Hostname
    //--------------------------------------------------

    String hostname = wifiStorage.loadHostname();

    if (hostname.isEmpty())
    {
        hostname = DEFAULT_HOSTNAME;
    }

    WiFi.setHostname(hostname.c_str());

    //--------------------------------------------------
    // Reset runtime state
    //--------------------------------------------------

    info.connected = false;
    info.state = R15Network::State::IDLE;
    info.status = WL_DISCONNECTED;

    info.ssid = "";
    info.hostname = hostname;

    info.ip = "";
    info.gateway = "";
    info.subnet = "";
    info.dns = "";

    info.mac = WiFi.macAddress();

    info.rssi = 0;
    info.channel = getRadioChannel();

    connectStart = 0;

    logger.info("Station Manager: ready");

    return true;
}


//==================================================
// Update
//==================================================

void StationManager::update()
{
    const wl_status_t currentStatus = WiFi.status();

    info.status = currentStatus;


    //--------------------------------------------------
    // CONNECTED
    //--------------------------------------------------

    if (currentStatus == WL_CONNECTED)
    {
        if (!info.connected)
        {
            info.connected = true;
            info.state = R15Network::State::CONNECTED;

            connectStart = 0;

            logger.info("WiFi connected");

            logger.info(
                "WiFi IP: " +
                WiFi.localIP().toString()
            );

            logger.info(
                "WiFi radio channel: " +
                String(getRadioChannel())
            );
        }

        //--------------------------------------------------
        // Refresh information continuously.
        //--------------------------------------------------

        updateInformation();

        return;
    }


    //--------------------------------------------------
    // CONNECTION ATTEMPT IN PROGRESS
    //--------------------------------------------------

    if (connectStart != 0)
    {
        info.state = R15Network::State::CONNECTING;

        //--------------------------------------------------
        // Connection timeout
        //--------------------------------------------------

        if (millis() - connectStart >=
            R15Network::DEFAULT_CONNECT_TIMEOUT)
        {
            logger.warn("WiFi connection timeout");

            //--------------------------------------------------
            // Abort only the STA connection.
            //
            // AP remains alive.
            //--------------------------------------------------

            WiFi.disconnect(false);

            info.connected = false;
            info.state = R15Network::State::FAILED;
            info.status = WL_DISCONNECTED;

            clearConnectionInformation();

            connectStart = 0;

            //--------------------------------------------------
            // IMPORTANT:
            //
            // Do not immediately call WiFi.begin().
            //
            // Give the ESP32 WiFi driver time to finish
            // the disconnect/connection transition.
            //--------------------------------------------------

            return;
        }

        //--------------------------------------------------
        // Still waiting for the current attempt.
        //--------------------------------------------------

        return;
    }


    //--------------------------------------------------
    // CONNECTION WAS LOST
    //--------------------------------------------------

    if (info.connected)
    {
        logger.warn("WiFi connection lost");

        info.connected = false;
        info.state = R15Network::State::DISCONNECTED;

        clearConnectionInformation();

        //--------------------------------------------------
        // Do not immediately reconnect here.
        //
        // The ESP32 WiFi driver may still be processing
        // the disconnect event.
        //--------------------------------------------------

        connectStart = 0;
    }


    //--------------------------------------------------
    // AUTOMATIC RECONNECT
    //--------------------------------------------------

    if (!reconnectEnabled)
    {
        return;
    }


    //--------------------------------------------------
    // Reconnect timer
    //
    // Static timer prevents reconnect attempts from
    // happening immediately after a disconnect.
    //--------------------------------------------------

    static unsigned long lastReconnect = 0;

    const unsigned long now = millis();

    if (now - lastReconnect <
        R15Network::DEFAULT_RECONNECT_INTERVAL)
    {
        return;
    }

    lastReconnect = now;


    //--------------------------------------------------
    // Make absolutely sure STA is not already connected
    // or transitioning.
    //
    // WL_IDLE_STATUS means the interface is idle and
    // ready for a new connection attempt.
    //--------------------------------------------------

    if (WiFi.status() == WL_CONNECTED)
    {
        return;
    }


    //--------------------------------------------------
    // Load credentials from WiFiStorage.
    //--------------------------------------------------

    R15Network::Credentials credentials;

    if (!wifiStorage.loadCredentials(credentials))
    {
        logger.warn(
            "WiFi reconnect skipped: no stored credentials"
        );

        return;
    }


    //--------------------------------------------------
    // Validate credentials.
    //--------------------------------------------------

    if (credentials.ssid.isEmpty())
    {
        logger.warn(
            "WiFi reconnect skipped: stored SSID empty"
        );

        return;
    }


    //--------------------------------------------------
    // Reconnect.
    //--------------------------------------------------

    logger.info(
        "WiFi reconnecting to " +
        credentials.ssid
    );

    info.state = R15Network::State::RECONNECTING;

    //--------------------------------------------------
    // AP + STA must remain active.
    //--------------------------------------------------

    WiFi.mode(WIFI_AP_STA);

    //--------------------------------------------------
    // Start a fresh STA connection.
    //--------------------------------------------------

    WiFi.begin(
        credentials.ssid.c_str(),
        credentials.password.c_str()
    );

    //--------------------------------------------------
    // Runtime information.
    //--------------------------------------------------

    info.ssid = credentials.ssid;

    info.connected = false;
    info.status = WL_IDLE_STATUS;

    info.channel = getRadioChannel();

    //--------------------------------------------------
    // Start timeout window.
    //--------------------------------------------------

    connectStart = millis();
}


//==================================================
// Connect using stored credentials
//==================================================

bool StationManager::connect()
{
    R15Network::Credentials credentials;

    if (!wifiStorage.loadCredentials(credentials))
    {
        logger.warn(
            "No WiFi credentials stored"
        );

        return false;
    }

    if (credentials.ssid.isEmpty())
    {
        logger.warn(
            "Stored WiFi SSID is empty"
        );

        return false;
    }

    return connect(
        credentials.ssid,
        credentials.password
    );
}


//==================================================
// Connect using supplied credentials
//==================================================

bool StationManager::connect(
    const String &ssid,
    const String &passwordValue
)
{
    //--------------------------------------------------
    // Validate SSID.
    //--------------------------------------------------

    if (ssid.isEmpty())
    {
        logger.warn("SSID is empty");

        return false;
    }


    //--------------------------------------------------
    // IMPORTANT:
    //
    // Never start another WiFi.begin() while an existing
    // connection attempt is active.
    //--------------------------------------------------

    if (connectStart != 0)
    {
        logger.warn(
            "WiFi connection already in progress"
        );

        return false;
    }


    //--------------------------------------------------
    // If already connected, don't restart the connection.
    //--------------------------------------------------

    if (WiFi.status() == WL_CONNECTED)
    {
        logger.info("WiFi already connected");

        updateInformation();

        return true;
    }


    //--------------------------------------------------
    // Log.
    //--------------------------------------------------

    logger.info(
        "Connecting to " +
        ssid
    );


    //--------------------------------------------------
    // ALWAYS keep AP + STA active.
    //--------------------------------------------------

    WiFi.mode(WIFI_AP_STA);


    //--------------------------------------------------
    // Start STA connection.
    //--------------------------------------------------

    WiFi.begin(
        ssid.c_str(),
        passwordValue.c_str()
    );


    //--------------------------------------------------
    // Runtime state.
    //--------------------------------------------------

    connectStart = millis();

    info.connected = false;
    info.state = R15Network::State::CONNECTING;
    info.status = WL_IDLE_STATUS;

    //--------------------------------------------------
    // Keep SSID available during connection attempt.
    //--------------------------------------------------

    info.ssid = ssid;


    //--------------------------------------------------
    // Clear old connection information.
    //--------------------------------------------------

    clearConnectionInformation();

    return true;
}


//==================================================
// Disconnect
//==================================================

void StationManager::disconnect()
{
    //--------------------------------------------------
    // Disable automatic reconnect temporarily.
    //
    // This prevents update() from immediately starting
    // another connection after a manual disconnect.
    //--------------------------------------------------

    reconnectEnabled = false;

    //--------------------------------------------------
    // Disconnect STA only.
    //
    // AP remains running.
    //--------------------------------------------------

    WiFi.disconnect(false);

    info.connected = false;
    info.state = R15Network::State::DISCONNECTED;
    info.status = WL_DISCONNECTED;

    clearConnectionInformation();

    connectStart = 0;

    logger.info("WiFi disconnected");
}


//==================================================
// Status
//==================================================

bool StationManager::isConnected() const
{
    return WiFi.status() == WL_CONNECTED;
}


bool StationManager::isConnecting() const
{
    return
        !info.connected &&
        connectStart != 0;
}


R15Network::State StationManager::getState() const
{
    return info.state;
}


//==================================================
// Information Getters
//==================================================

String StationManager::getSSID() const
{
    return info.ssid;
}


String StationManager::getHostname() const
{
    return WiFi.getHostname();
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
// Update Information
//==================================================

void StationManager::updateInformation()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        return;
    }


    //--------------------------------------------------
    // Basic state.
    //--------------------------------------------------

    info.connected = true;
    info.state = R15Network::State::CONNECTED;
    info.status = WL_CONNECTED;


    //--------------------------------------------------
    // STA information.
    //--------------------------------------------------

    info.ssid = WiFi.SSID();

    info.hostname = WiFi.getHostname();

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


    //--------------------------------------------------
    // Actual shared radio channel.
    //
    // In AP+STA mode the ESP32 uses one 2.4 GHz radio.
    //
    // Therefore this is the actual channel currently
    // being used by the radio.
    //--------------------------------------------------

    info.channel = getRadioChannel();
}


//==================================================
// Get actual ESP32 radio channel
//==================================================

uint8_t StationManager::getRadioChannel() const
{
    uint8_t primaryChannel = 0;

    wifi_second_chan_t secondaryChannel =
        WIFI_SECOND_CHAN_NONE;

    esp_err_t result =
        esp_wifi_get_channel(
            &primaryChannel,
            &secondaryChannel
        );

    if (result != ESP_OK)
    {
        return 0;
    }

    return primaryChannel;
}


//==================================================
// Clear STA connection information
//==================================================

void StationManager::clearConnectionInformation()
{
    //--------------------------------------------------
    // IMPORTANT:
    //
    // Do NOT clear info.ssid.
    //
    // SSID remains useful for runtime status.
    // Reconnect credentials always come from WiFiStorage.
    //--------------------------------------------------

    info.ip = "";
    info.gateway = "";
    info.subnet = "";
    info.dns = "";

    info.rssi = 0;

    //--------------------------------------------------
    // Keep reporting the actual radio channel.
    //
    // AP may still be running.
    //--------------------------------------------------

    info.channel = getRadioChannel();
}
