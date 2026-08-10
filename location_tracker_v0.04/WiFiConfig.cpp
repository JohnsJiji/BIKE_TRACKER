
#include "WiFiConfig.h"

//==================================================
// Global Instance
//==================================================

WiFiConfig wifiConfig;


//==================================================
// Constructor
//==================================================

WiFiConfig::WiFiConfig()
{
    initialized = false;

    profileCount = 0;

    activeProfile = -1;
}


//==================================================
// Begin
//==================================================

bool WiFiConfig::begin()
{
    if (initialized)
    {
        return true;
    }

    clear();

    initialized = true;

    return true;
}


//==================================================
// Clear
//==================================================

void WiFiConfig::clear()
{
    for (
        uint8_t i = 0;
        i < WIFI_CONFIG_MAX_PROFILES;
        i++
    )
    {
        profiles[i].ssid = "";
        profiles[i].password = "";
        profiles[i].hostname = "";
        profiles[i].enabled = true;
    }

    profileCount = 0;

    activeProfile = -1;
}


//==================================================
// Add Profile
//==================================================

bool WiFiConfig::addProfile(
    const String &ssid,
    const String &password
)
{
    return addProfile(
        ssid,
        password,
        ""
    );
}


//==================================================
// Add Profile With Hostname
//==================================================

bool WiFiConfig::addProfile(
    const String &ssid,
    const String &password,
    const String &hostname
)
{
    if (!initialized)
    {
        return false;
    }

    if (ssid.isEmpty())
    {
        return false;
    }

    if (
        password.length() > 0 &&
        password.length() < 8
    )
    {
        return false;
    }

    if (
        profileCount >=
        WIFI_CONFIG_MAX_PROFILES
    )
    {
        return false;
    }


    //--------------------------------------------------
    // Prevent duplicate SSIDs
    //--------------------------------------------------

    for (
        uint8_t i = 0;
        i < profileCount;
        i++
    )
    {
        if (profiles[i].ssid == ssid)
        {
            return false;
        }
    }


    //--------------------------------------------------
    // Create profile
    //--------------------------------------------------

    profiles[profileCount].ssid =
        ssid;

    profiles[profileCount].password =
        password;

    profiles[profileCount].hostname =
        hostname;

    profiles[profileCount].enabled =
        true;


    //--------------------------------------------------
    // First profile becomes active
    //--------------------------------------------------

    if (activeProfile < 0)
    {
        activeProfile =
            profileCount;
    }


    profileCount++;

    return true;
}


//==================================================
// Remove Profile
//==================================================

bool WiFiConfig::removeProfile(
    uint8_t index
)
{
    if (!initialized)
    {
        return false;
    }

    if (index >= profileCount)
    {
        return false;
    }


    //--------------------------------------------------
    // Shift profiles
    //--------------------------------------------------

    for (
        uint8_t i = index;
        i + 1 < profileCount;
        i++
    )
    {
        profiles[i] =
            profiles[i + 1];
    }


    //--------------------------------------------------
    // Clear last entry
    //--------------------------------------------------

    uint8_t last =
        profileCount - 1;

    profiles[last].ssid = "";
    profiles[last].password = "";
    profiles[last].hostname = "";
    profiles[last].enabled = true;

    profileCount--;


    //--------------------------------------------------
    // Adjust active profile
    //--------------------------------------------------

    if (profileCount == 0)
    {
        activeProfile = -1;
    }
    else if (activeProfile == index)
    {
        if (index >= profileCount)
        {
            activeProfile =
                profileCount - 1;
        }
        else
        {
            activeProfile =
                index;
        }
    }
    else if (activeProfile > index)
    {
        activeProfile--;
    }

    return true;
}


//==================================================
// Update Profile
//==================================================

bool WiFiConfig::updateProfile(
    uint8_t index,
    const String &ssid,
    const String &password
)
{
    if (!initialized)
    {
        return false;
    }

    if (index >= profileCount)
    {
        return false;
    }

    if (ssid.isEmpty())
    {
        return false;
    }

    if (
        password.length() > 0 &&
        password.length() < 8
    )
    {
        return false;
    }


    //--------------------------------------------------
    // Check duplicate SSID
    //--------------------------------------------------

    for (
        uint8_t i = 0;
        i < profileCount;
        i++
    )
    {
        if (
            i != index &&
            profiles[i].ssid == ssid
        )
        {
            return false;
        }
    }


    profiles[index].ssid =
        ssid;

    profiles[index].password =
        password;

    return true;
}


//==================================================
// Get Profile
//==================================================

bool WiFiConfig::getProfile(
    uint8_t index,
    WiFiProfile &profile
) const
{
    if (!initialized)
    {
        return false;
    }

    if (index >= profileCount)
    {
        return false;
    }

    profile =
        profiles[index];

    return true;
}


//==================================================
// Profile Count
//==================================================

uint8_t WiFiConfig::getProfileCount() const
{
    return profileCount;
}


//==================================================
// Has Profiles
//==================================================

bool WiFiConfig::hasProfiles() const
{
    return profileCount > 0;
}


//==================================================
// Set Active Profile
//==================================================

bool WiFiConfig::setActiveProfile(
    uint8_t index
)
{
    if (!initialized)
    {
        return false;
    }

    if (index >= profileCount)
    {
        return false;
    }

    if (!profiles[index].enabled)
    {
        return false;
    }

    activeProfile =
        index;

    return true;
}


//==================================================
// Get Active Profile Index
//==================================================

int8_t WiFiConfig::getActiveProfile() const
{
    return activeProfile;
}


//==================================================
// Get Active Profile
//==================================================

bool WiFiConfig::getActiveProfile(
    WiFiProfile &profile
) const
{
    if (!initialized)
    {
        return false;
    }

    if (
        activeProfile < 0 ||
        activeProfile >= profileCount
    )
    {
        return false;
    }

    profile =
        profiles[activeProfile];

    return true;
}


//==================================================
// Enable / Disable Profile
//==================================================

bool WiFiConfig::setProfileEnabled(
    uint8_t index,
    bool enabled
)
{
    if (!initialized)
    {
        return false;
    }

    if (index >= profileCount)
    {
        return false;
    }


    profiles[index].enabled =
        enabled;


    //--------------------------------------------------
    // If disabling active profile, find another one.
    //--------------------------------------------------

    if (
        !enabled &&
        activeProfile == index
    )
    {
        activeProfile = -1;

        for (
            uint8_t i = 0;
            i < profileCount;
            i++
        )
        {
            if (profiles[i].enabled)
            {
                activeProfile = i;
                break;
            }
        }
    }


    return true;
}


//==================================================
// Is Profile Enabled
//==================================================

bool WiFiConfig::isProfileEnabled(
    uint8_t index
) const
{
    if (index >= profileCount)
    {
        return false;
    }

    return profiles[index].enabled;
}
