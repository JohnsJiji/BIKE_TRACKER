#include "WiFiConfig.h"
WiFiConfig wifiConfig;
WiFiConfig::WiFiConfig() : initialized(false), profileCount(0), activeProfile(-1) {}
bool WiFiConfig::begin() { if (!initialized) { clear(); initialized = true; } return true; }
void WiFiConfig::clear() { for (auto& p : profiles) p = WiFiProfile(); profileCount = 0; activeProfile = -1; }
bool WiFiConfig::addProfile(const String& s, const String& p) { return addProfile(s,p,""); }
bool WiFiConfig::addProfile(const String& s, const String& p, const String& h) {
    if (!initialized || s.isEmpty() || (p.length() > 0 && p.length() < 8) || profileCount >= WIFI_CONFIG_MAX_PROFILES) return false;
    for (uint8_t i=0;i<profileCount;i++) if (profiles[i].ssid == s) return false;
    profiles[profileCount] = {s,p,h,true};
    if (activeProfile < 0) activeProfile = profileCount;
    ++profileCount; return true;
}
bool WiFiConfig::removeProfile(uint8_t i) {
    if (!initialized || i >= profileCount) return false;
    for (uint8_t j=i;j+1<profileCount;j++) profiles[j]=profiles[j+1];
    profiles[profileCount-1]=WiFiProfile(); --profileCount;
    if (!profileCount) activeProfile=-1;
    else if (activeProfile == i) activeProfile = (i < profileCount) ? i : profileCount-1;
    else if (activeProfile > i) --activeProfile;
    return true;
}
bool WiFiConfig::updateProfile(uint8_t i,const String& s,const String& p) {
    if (!initialized || i>=profileCount || s.isEmpty() || (p.length()>0 && p.length()<8)) return false;
    for (uint8_t j=0;j<profileCount;j++) if (j!=i && profiles[j].ssid==s) return false;
    profiles[i].ssid=s; profiles[i].password=p; return true;
}
bool WiFiConfig::getProfile(uint8_t i, WiFiProfile& p) const { if (!initialized || i>=profileCount) return false; p=profiles[i]; return true; }
uint8_t WiFiConfig::getProfileCount() const { return profileCount; }
bool WiFiConfig::hasProfiles() const { return profileCount>0; }
bool WiFiConfig::setActiveProfile(uint8_t i) { if (!initialized || i>=profileCount || !profiles[i].enabled) return false; activeProfile=i; return true; }
int8_t WiFiConfig::getActiveProfile() const { return activeProfile; }
bool WiFiConfig::getActiveProfile(WiFiProfile& p) const { if (!initialized || activeProfile<0 || activeProfile>=profileCount) return false; p=profiles[activeProfile]; return true; }
bool WiFiConfig::setProfileEnabled(uint8_t i,bool e) {
    if (!initialized || i>=profileCount) return false; profiles[i].enabled=e;
    if (!e && activeProfile==i) { activeProfile=-1; for(uint8_t j=0;j<profileCount;j++) if(profiles[j].enabled){activeProfile=j;break;} }
    return true;
}
bool WiFiConfig::isProfileEnabled(uint8_t i) const { return i<profileCount && profiles[i].enabled; }
