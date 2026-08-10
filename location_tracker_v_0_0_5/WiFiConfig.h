#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H
#include <Arduino.h>
#include "WiFiTypes.h"
constexpr uint8_t WIFI_CONFIG_MAX_PROFILES = 5;
struct WiFiProfile { String ssid; String password; String hostname; bool enabled = true; };
class WiFiConfig {
public:
    WiFiConfig();
    bool begin(); void clear();
    bool addProfile(const String& ssid, const String& password);
    bool addProfile(const String& ssid, const String& password, const String& hostname);
    bool removeProfile(uint8_t index);
    bool updateProfile(uint8_t index, const String& ssid, const String& password);
    bool getProfile(uint8_t index, WiFiProfile& profile) const;
    uint8_t getProfileCount() const; bool hasProfiles() const;
    bool setActiveProfile(uint8_t index); int8_t getActiveProfile() const;
    bool getActiveProfile(WiFiProfile& profile) const;
    bool setProfileEnabled(uint8_t index, bool enabled); bool isProfileEnabled(uint8_t index) const;
private:
    bool initialized; WiFiProfile profiles[WIFI_CONFIG_MAX_PROFILES]; uint8_t profileCount; int8_t activeProfile;
};
extern WiFiConfig wifiConfig;
#endif
