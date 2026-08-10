
#include "APManager.h"

#include <WiFi.h>
#include <esp_wifi.h>

//==================================================
// Global Instance
//==================================================

APManager apManager;


//==================================================
// Constructor
//==================================================

APManager::APManager()
{
    initialized = false;

    info.running = false;
    info.ssid = "";
    info.ip = "";
    info.clients = 0;
    info.channel = 0;
}


//==================================================
// Begin
//==================================================

bool APManager::begin()
{
    logger.info("AP Manager: begin");

    initialized = true;

    info.running = false;
    info.ssid = "";
    info.ip = "";
    info.clients = 0;
    info.channel = getRadioChannel();

    logger.info("AP Manager: ready");

    return true;
}


//==================================================
// Update
//==================================================

void APManager::update()
{
    if (!initialized)
    {
        return;
    }

    if (!info.running)
    {
        return;
    }

    //--------------------------------------------------
    // Runtime AP information
    //--------------------------------------------------

    info.clients =
        WiFi.softAPgetStationNum();

    info.ip =
        WiFi.softAPIP().toString();

    //--------------------------------------------------
    // IMPORTANT
    //
    // AP + STA share one physical WiFi radio.
    //
    // Therefore the AP channel can change when STA
    // connects to another channel.
    //
    // Always report the actual radio channel.
    //--------------------------------------------------

    uint8_t actualChannel = getRadioChannel();

    if (actualChannel != 0)
    {
        info.channel = actualChannel;
    }
}


//==================================================
// Start using configured defaults
//==================================================

bool APManager::start()
{
    return start(
        DEFAULT_AP_NAME,
        DEFAULT_AP_PASSWORD,
        1,      // requested channel
        false,  // hidden
        4       // max clients
    );
}


//==================================================
// Start Access Point
//==================================================

bool APManager::start(
    const String &ssid,
    const String &password,
    uint8_t channel,
    bool hidden,
    uint8_t maxConnections)
{
    if (!initialized)
    {
        logger.warn(
            "AP Manager: not initialized"
        );

        return false;
    }


    //--------------------------------------------------
    // Validate SSID
    //--------------------------------------------------

    if (ssid.isEmpty())
    {
        logger.warn(
            "AP Manager: SSID is empty"
        );

        return false;
    }


    //--------------------------------------------------
    // Validate password
    //--------------------------------------------------

    if (password.length() > 0 &&
        password.length() < 8)
    {
        logger.warn(
            "AP Manager: password must be at least 8 characters"
        );

        return false;
    }


    //--------------------------------------------------
    // Validate requested channel
    //--------------------------------------------------

    if (channel < 1 || channel > 13)
    {
        logger.warn(
            "AP Manager: invalid channel"
        );

        return false;
    }


    //--------------------------------------------------
    // Log
    //--------------------------------------------------

    logger.info(
        "AP Manager: starting " + ssid
    );


    //--------------------------------------------------
    // IMPORTANT
    //
    // DO NOT use:
    //
    //     WiFi.mode(WIFI_AP)
    //
    // here.
    //
    // That can disable the STA interface.
    //
    // The v0.3.0 architecture requires AP + STA.
    //--------------------------------------------------

    WiFi.mode(WIFI_AP_STA);

    delay(50);


    //--------------------------------------------------
    // Start AP
    //--------------------------------------------------

    bool result = false;

    if (password.isEmpty())
    {
        result = WiFi.softAP(
            ssid.c_str(),
            nullptr,
            channel,
            hidden,
            maxConnections
        );
    }
    else
    {
        result = WiFi.softAP(
            ssid.c_str(),
            password.c_str(),
            channel,
            hidden,
            maxConnections
        );
    }


    //--------------------------------------------------
    // Failed
    //--------------------------------------------------

    if (!result)
    {
        logger.warn(
            "AP Manager: failed to start"
        );

        info.running = false;
        info.clients = 0;
        info.ip = "";
        info.channel = getRadioChannel();

        return false;
    }


    //--------------------------------------------------
    // Store AP information
    //--------------------------------------------------

    info.running = true;
    info.ssid = ssid;

    info.ip =
        WiFi.softAPIP().toString();

    info.clients =
        WiFi.softAPgetStationNum();


    //--------------------------------------------------
    // IMPORTANT
    //
    // Do not blindly use the requested channel here.
    //
    // AP + STA uses one shared radio.
    //
    // If STA is already connected, the radio channel
    // may already be different from the requested AP
    // channel.
    //--------------------------------------------------

    uint8_t actualChannel =
        getRadioChannel();

    if (actualChannel != 0)
    {
        info.channel = actualChannel;
    }
    else
    {
        info.channel = channel;
    }


    //--------------------------------------------------
    // Logging
    //--------------------------------------------------

    logger.info(
        "AP Manager: started"
    );

    logger.info(
        "AP IP: " +
        info.ip
    );

    logger.info(
        "AP radio channel: " +
        String(info.channel)
    );


    return true;
}


//==================================================
// Stop Access Point
//==================================================

void APManager::stop()
{
    if (!info.running)
    {
        return;
    }


    logger.info(
        "AP Manager: stopping"
    );


    //--------------------------------------------------
    // Stop AP only
    //--------------------------------------------------

    WiFi.softAPdisconnect(true);


    //--------------------------------------------------
    // Clear AP state
    //--------------------------------------------------

    info.running = false;
    info.clients = 0;
    info.ip = "";


    //--------------------------------------------------
    // Keep the actual radio channel.
    //
    // STA may still be connected.
    //--------------------------------------------------

    info.channel =
        getRadioChannel();


    logger.info(
        "AP Manager: stopped"
    );
}


//==================================================
// Is Running
//==================================================

bool APManager::isRunning() const
{
    return info.running;
}


//==================================================
// Client Count
//==================================================

uint8_t APManager::getClientCount() const
{
    if (!info.running)
    {
        return 0;
    }

    return info.clients;
}


//==================================================
// SSID
//==================================================

String APManager::getSSID() const
{
    return info.ssid;
}


//==================================================
// IP
//==================================================

String APManager::getIP() const
{
    return info.ip;
}


//==================================================
// Channel
//==================================================

uint8_t APManager::getChannel() const
{
    return info.channel;
}


//==================================================
// Complete Information
//==================================================

R15Network::APInfo APManager::getInfo() const
{
    return info;
}


//==================================================
// Get Actual ESP32 Radio Channel
//==================================================
//
// AP + STA share the same physical WiFi radio.
//
// Therefore this is the authoritative channel.
//
// Example:
//
// STA connects to channel 11:
//
//     Radio       = 11
//     STA         = 11
//     AP          = 11
//
// STA connects to channel 1:
//
//     Radio       = 1
//     STA         = 1
//     AP          = 1
//
//==================================================

uint8_t APManager::getRadioChannel() const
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
