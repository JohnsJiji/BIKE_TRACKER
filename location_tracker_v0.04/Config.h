/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Global Core Operating Configurations
Version : 1.2.0
--------------------------------------------------
*/

#ifndef CONFIG_H
#define CONFIG_H

// Debug Controller Configuration
#define DEBUG_ENABLED         true

// Stored Fallback Wi-Fi Station Profiles (Change to match your home setup)
#define DEFAULT_WIFI_SSID     "Johns"
#define DEFAULT_WIFI_PASS     "1234567890"

// Local Asset Access Point Configuration Parameters (AP Mode)
#define DEFAULT_AP_NAME       "BIKE_1"
#define DEFAULT_AP_PASSWORD   "1234567890"
#define DEFAULT_HOSTNAME      "bike_tracker" // Tied directly to the cloud device identity string
#define WEB_PORT              80

// System Event Logger Setup
#define LOGGER_ENABLE         true
#define LOGGER_LEVEL_INFO     true
#define LOGGER_LEVEL_DEBUG    true

// Core Processing Frequencies
#define POSITION_INTERVAL_MS  4000  // Satellite telemetry check rate
#define STREAM_INTERVAL_MS    10000 // Cloud data sync transmission rate (Every 10 seconds)

// CircuitDigest GeoLinker Production API Credentials
const char CIRCUIT_DIGEST_ENDPOINT[] = "https://circuitdigest.cloud";
const char CIRCUIT_DIGEST_API_KEY[]  = "cd_bik_090826_GAxAXi"; // Replace with your Bearer Authorization Token
const char DEVICE_ID[]                 = "9b1ae60049becd4597f0aa170754bdd2";

// Cellular 4G LTE GPRS Operator APN Name Configuration
const char CELLULAR_CARRIER_APN[]    = "jionet"; // Jio="jionet", Airtel="airtelgprs.com", Vi="www"

#endif // CONFIG_H
