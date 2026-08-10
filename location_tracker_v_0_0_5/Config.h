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

/// ============================================================
// CLOUD / GEOLINKER
// ============================================================

#define CLOUD_API_URL \
    "https://circuitdigest.cloud/api/v1/geolinker"

#define CLOUD_API_KEY \
    "cd_bik_090826_GAxAXi"

#define CLOUD_DEVICE_ID \
    "610ee542-b9b7-4107-80e2-0760f74f6bba"

#define CLOUD_CONNECT_TIMEOUT_MS 15000
#define CLOUD_HTTP_TIMEOUT_MS    15000

#define CLOUD_UPLOAD_INTERVAL_MS 10000


// Cellular 4G LTE GPRS Operator APN Name Configuration
const char CELLULAR_CARRIER_APN[]    = "jionet"; // Jio="jionet", Airtel="airtelgprs.com", Vi="www"

#endif // CONFIG_H
