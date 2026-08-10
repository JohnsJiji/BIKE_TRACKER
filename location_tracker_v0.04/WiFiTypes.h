/*
--------------------------------------------------
R15 Guardian Firmware
Module  : WiFi Types
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
License : MIT
--------------------------------------------------
*/
#ifndef WIFI_TYPES_H
#define WIFI_TYPES_H

#include <Arduino.h>
#include <WiFi.h>

namespace R15Network
{

//==================================================
// Network Defaults
//==================================================

static constexpr uint16_t DEFAULT_WEB_PORT = 80;

static constexpr uint32_t DEFAULT_CONNECT_TIMEOUT = 20000;

static constexpr uint32_t DEFAULT_RECONNECT_INTERVAL = 10000;

static constexpr uint8_t DEFAULT_MAX_RETRY = 5;


//==================================================
// WiFi Mode
//==================================================

enum class Mode : uint8_t
{
    NONE = 0,
    ACCESS_POINT,
    STATION,
    AP_STATION
};


//==================================================
// Connection State
//
// This represents the STA/network connection
// lifecycle.
//
// AP availability is represented separately by
// Mode::ACCESS_POINT / Mode::AP_STATION.
//==================================================

enum class State : uint8_t
{
    IDLE = 0,
    STARTING,
    CONNECTING,
    CONNECTED,
    DISCONNECTED,
    RECONNECTING,
    FAILED
};


//==================================================
// Security
//==================================================

enum class Security : uint8_t
{
    OPEN = 0,
    WEP,
    WPA,
    WPA2,
    WPA3,
    UNKNOWN
};


//==================================================
// WiFi Credentials
//==================================================

struct Credentials
{
    String ssid;
    String password;
    String hostname;

    bool valid = false;
};


//==================================================
// Station Information
//==================================================

struct StationInfo
{
    //--------------------------------------------------
    // Connection
    //--------------------------------------------------

    bool connected = false;

    State state = State::IDLE;

    wl_status_t status = WL_DISCONNECTED;


    //--------------------------------------------------
    // Identity
    //--------------------------------------------------

    String ssid;
    String hostname;
    String mac;


    //--------------------------------------------------
    // Network configuration
    //--------------------------------------------------

    String ip;
    String gateway;
    String subnet;
    String dns;


    //--------------------------------------------------
    // Radio
    //--------------------------------------------------

    int32_t rssi = 0;

    uint8_t channel = 0;
};


//==================================================
// Access Point Information
//==================================================

struct APInfo
{
    //--------------------------------------------------
    // Runtime
    //--------------------------------------------------

    bool running = false;

    //--------------------------------------------------
    // Identity
    //--------------------------------------------------

    String ssid;

    //--------------------------------------------------
    // Network
    //--------------------------------------------------

    String ip;

    //--------------------------------------------------
    // Clients
    //--------------------------------------------------

    uint8_t clients = 0;

    //--------------------------------------------------
    // Actual AP/radio channel
    //--------------------------------------------------

    uint8_t channel = 0;
};


//==================================================
// Scan Result
//==================================================

struct ScanResult
{
    String ssid;

    int32_t rssi = 0;

    uint8_t channel = 0;

    Security security = Security::UNKNOWN;

    bool hidden = false;
};


//==================================================
// Complete Network Status
//==================================================

struct Status
{
    //--------------------------------------------------
    // Combined mode
    //--------------------------------------------------

    Mode mode = Mode::NONE;


    //--------------------------------------------------
    // Station lifecycle state
    //--------------------------------------------------

    State state = State::IDLE;


    //--------------------------------------------------
    // Station
    //--------------------------------------------------

    StationInfo station;


    //--------------------------------------------------
    // Access Point
    //--------------------------------------------------

    APInfo accessPoint;
};


} // namespace R15Network

#endif