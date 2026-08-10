
#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include <Arduino.h>

#include "WiFiTypes.h"

//==================================================
// Configuration Limits
//==================================================

static constexpr uint8_t WIFI_CONFIG_MAX_PROFILES = 5;


//==================================================
// WiFi Profile
//==================================================

struct WiFiProfile
{
    String ssid;
    String password;
    String hostname;

    bool enabled = true;
};


//==================================================
// WiFi Configuration Manager
//==================================================

class WiFiConfig
{
public:

    WiFiConfig();


    //==================================================
    // Core
    //==================================================

    bool begin();

    void clear();


    //==================================================
    // Profiles
    //==================================================

    bool addProfile(
        const String &ssid,
        const String &password
    );

    bool addProfile(
        const String &ssid,
        const String &password,
        const String &hostname
    );

    bool removeProfile(
        uint8_t index
    );

    bool updateProfile(
        uint8_t index,
        const String &ssid,
        const String &password
    );

    bool getProfile(
        uint8_t index,
        WiFiProfile &profile
    ) const;


    //==================================================
    // Profile Information
    //==================================================

    uint8_t getProfileCount() const;

    bool hasProfiles() const;


    //==================================================
    // Active Profile
    //==================================================

    bool setActiveProfile(
        uint8_t index
    );

    int8_t getActiveProfile() const;

    bool getActiveProfile(
        WiFiProfile &profile
    ) const;


    //==================================================
    // Enable / Disable
    //==================================================

    bool setProfileEnabled(
        uint8_t index,
        bool enabled
    );

    bool isProfileEnabled(
        uint8_t index
    ) const;


private:

    bool initialized;

    WiFiProfile profiles[
        WIFI_CONFIG_MAX_PROFILES
    ];

    uint8_t profileCount;

    int8_t activeProfile;
};


//==================================================
// Global Instance
//==================================================

extern WiFiConfig wifiConfig;

#endif