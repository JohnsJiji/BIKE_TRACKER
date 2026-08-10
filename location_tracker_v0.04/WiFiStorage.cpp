
/*
--------------------------------------------------
R15 Guardian Firmware
Module  : WiFi Storage
Version : 0.3.0
Board   : Waveshare ESP32-S3 SIM7670G
License : MIT
--------------------------------------------------
*/

#include "WiFiStorage.h"

//==================================================
// Global Instance
//==================================================

WiFiStorage wifiStorage;

//==================================================
// Constructor
//==================================================

WiFiStorage::WiFiStorage()
    : ready(false)
{
}

//==================================================
// Begin
//==================================================

bool WiFiStorage::begin()
{
    if (ready)
    {
        return true;
    }

    if (!preferences.begin(NAMESPACE, false))
    {
        Serial.println(
            "[ERROR] WiFiStorage: Preferences begin failed"
        );

        return false;
    }

    ready = true;

    Serial.println(
        "[OK] WiFiStorage ready"
    );

    if (hasCredentials())
    {
        Serial.println(
            "[INFO] WiFiStorage: credentials found"
        );
    }
    else
    {
        Serial.println(
            "[INFO] WiFiStorage: no credentials stored"
        );
    }

    return true;
}

//==================================================
// End
//==================================================

void WiFiStorage::end()
{
    if (!ready)
    {
        return;
    }

    preferences.end();

    ready = false;

    Serial.println(
        "[OK] WiFiStorage closed"
    );
}

//==================================================
// Save Credentials
//==================================================

bool WiFiStorage::saveCredentials(
    const R15Network::Credentials& credentials
)
{
    if (!ready)
    {
        return false;
    }

    if (credentials.ssid.length() == 0)
    {
        Serial.println(
            "[ERROR] WiFiStorage: SSID empty"
        );

        return false;
    }

    preferences.putString(
        KEY_SSID,
        credentials.ssid
    );

    preferences.putString(
        KEY_PASSWORD,
        credentials.password
    );

    preferences.putString(
        KEY_HOSTNAME,
        credentials.hostname
    );

    Serial.println(
        "[OK] WiFiStorage: credentials saved"
    );

    Serial.print("SSID: ");
    Serial.println(credentials.ssid);

    return true;
}

//==================================================
// Load Credentials
//==================================================

bool WiFiStorage::loadCredentials(
    R15Network::Credentials& credentials
)
{
    if (!ready)
    {
        credentials.valid = false;
        return false;
    }

    credentials.ssid =
        preferences.getString(
            KEY_SSID,
            ""
        );

    credentials.password =
        preferences.getString(
            KEY_PASSWORD,
            ""
        );

    credentials.hostname =
        preferences.getString(
            KEY_HOSTNAME,
            ""
        );

    credentials.valid =
        credentials.ssid.length() > 0;

    return credentials.valid;
}

//==================================================
// Has Credentials
//==================================================

bool WiFiStorage::hasCredentials()
{
    if (!ready)
    {
        return false;
    }

    return preferences.getString(
        KEY_SSID,
        ""
    ).length() > 0;
}

//==================================================
// Load SSID
//==================================================

String WiFiStorage::loadSSID()
{
    if (!ready)
    {
        return "";
    }

    return preferences.getString(
        KEY_SSID,
        ""
    );
}

//==================================================
// Load Password
//==================================================

String WiFiStorage::loadPassword()
{
    if (!ready)
    {
        return "";
    }

    return preferences.getString(
        KEY_PASSWORD,
        ""
    );
}

//==================================================
// Load Hostname
//==================================================

String WiFiStorage::loadHostname()
{
    if (!ready)
    {
        return "";
    }

    return preferences.getString(
        KEY_HOSTNAME,
        ""
    );
}

//==================================================
// Clear Credentials
//==================================================

bool WiFiStorage::clearCredentials()
{
    if (!ready)
    {
        return false;
    }

    preferences.remove(KEY_SSID);
    preferences.remove(KEY_PASSWORD);
    preferences.remove(KEY_HOSTNAME);

    Serial.println(
        "[OK] WiFiStorage: credentials cleared"
    );

    return true;
}

//==================================================
// Is Ready
//==================================================

bool WiFiStorage::isReady() const
{
    return ready;
}