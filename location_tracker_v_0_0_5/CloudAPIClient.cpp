#include "CloudAPIClient.h"

#include "Config.h"
#include "Logger.h"

#include <time.h>

// ============================================================
// GLOBAL OBJECT
// ============================================================

CloudAPIClient cloudAPIClient;


// ============================================================
// CONSTRUCTOR
// ============================================================

CloudAPIClient::CloudAPIClient()
{
    m_ready = false;
    m_busy = false;

    m_deviceID = CLOUD_DEVICE_ID;
    m_apiKey   = CLOUD_API_KEY;
    m_endpoint = CLOUD_API_URL;

    m_lastHTTPCode = 0;

    m_lastRequestTime = 0;
    m_lastSuccessTime = 0;

    m_failureCount = 0;

    m_lastUploadTime = 0;
}


// ============================================================
// BEGIN
// ============================================================

bool CloudAPIClient::begin()
{
    Serial.println("[INFO] Cloud Client: GeoLinker online");

    m_deviceID = CLOUD_DEVICE_ID;
    m_apiKey   = CLOUD_API_KEY;
    m_endpoint = CLOUD_API_URL;

    Serial.println("[INFO] Cloud Client: Device ID configured");
    Serial.println("[INFO] Cloud Client: Endpoint configured");

    m_ready = true;

    return true;
}


// ============================================================
// UPDATE
// ============================================================

bool CloudAPIClient::update()
{
    if (!m_ready)
        return false;

    return true;
}


// ============================================================
// WIFI AVAILABLE
// ============================================================

bool CloudAPIClient::isWiFiAvailable() const
{
    return WiFi.status() == WL_CONNECTED;
}


// ============================================================
// READY
// ============================================================

bool CloudAPIClient::isReady() const
{
    return m_ready;
}


// ============================================================
// TIMESTAMP
// ============================================================

String CloudAPIClient::getTimestamp()
{
    time_t now = time(nullptr);

    if (now < 1000000000)
    {
        Serial.println("[WARN] Cloud: valid system time unavailable");
        return "";
    }

    struct tm timeinfo;

    localtime_r(&now, &timeinfo);

    char buffer[32];

    snprintf(
        buffer,
        sizeof(buffer),
        "%04d-%02d-%02d %02d:%02d:%02d",

        timeinfo.tm_year + 1900,
        timeinfo.tm_mon + 1,
        timeinfo.tm_mday,

        timeinfo.tm_hour,
        timeinfo.tm_min,
        timeinfo.tm_sec
    );

    return String(buffer);
}


// ============================================================
// BUILD GPS PAYLOAD
// ============================================================

String CloudAPIClient::buildGPSPayload(
    double latitude,
    double longitude,
    float speed,
    float battery,
    float altitude,
    float heading,
    float temperature,
    float humidity,
    int signalStrength
)
{
    String timestamp = getTimestamp();

    if (timestamp.length() == 0)
    {
        return "";
    }

    String payload;

    payload.reserve(600);

    payload += "{";

    payload += "\"device_id\":\"";
    payload += m_deviceID;
    payload += "\",";

    payload += "\"timestamp\":[\"";
    payload += timestamp;
    payload += "\"],";

    payload += "\"lat\":[";
    payload += String(latitude, 6);
    payload += "],";

    payload += "\"long\":[";
    payload += String(longitude, 6);
    payload += "],";

    payload += "\"speed\":[";
    payload += String(speed, 1);
    payload += "],";

    payload += "\"battery\":[";
    payload += String(battery, 0);
    payload += "],";

    payload += "\"payload\":[";

    payload += "{";

    payload += "\"temperature\":";
    payload += String(temperature, 1);
    payload += ",";

    payload += "\"humidity\":";
    payload += String(humidity, 1);
    payload += ",";

    payload += "\"altitude\":";
    payload += String(altitude, 1);
    payload += ",";

    payload += "\"heading\":";
    payload += String(heading, 1);
    payload += ",";

    payload += "\"signal_strength\":";
    payload += String(signalStrength);

    payload += "}";

    payload += "]";

    payload += "}";

    return payload;
}


// ============================================================
// HTTP BEGIN
// ============================================================

bool CloudAPIClient::beginHTTP(
    HTTPClient &http,
    WiFiClientSecure &client,
    const String &url
)
{
    client.setInsecure();

    client.setTimeout(CLOUD_CONNECT_TIMEOUT_MS);

    http.setConnectTimeout(CLOUD_CONNECT_TIMEOUT_MS);

    http.setTimeout(CLOUD_HTTP_TIMEOUT_MS);

    Serial.println("[INFO] Cloud: Initializing HTTPS connection...");

    if (!http.begin(client, url))
    {
        Serial.println("[ERROR] Cloud: HTTPClient.begin() failed");
        return false;
    }

    Serial.println("[INFO] Cloud: HTTPClient.begin() OK");

    http.addHeader(
        "Content-Type",
        "application/json"
    );

    http.addHeader(
        "Accept",
        "application/json"
    );

    /*
     * GeoLinker API authentication:
     *
     * Authorization: API_KEY
     *
     * NOT:
     *
     * Authorization: Bearer API_KEY
     */

    http.addHeader(
        "Authorization",
        m_apiKey
    );

    http.addHeader(
        "User-Agent",
        "R15-Guardian/0.3.0"
    );

    Serial.println("[INFO] Cloud: HTTP headers configured");
    Serial.println("[INFO] Cloud: HTTPS connection initialized");

    return true;
}


// ============================================================
// PROCESS WIFI TRANSMISSION
// ============================================================

bool CloudAPIClient::processWiFiTransmission(
    const String &payload
)
{
    if (!isWiFiAvailable())
    {
        Serial.println(
            "[WARN] Cloud: WiFi unavailable"
        );

        return false;
    }

    if (m_busy)
    {
        Serial.println(
            "[WARN] Cloud: transmission already busy"
        );

        return false;
    }

    m_busy = true;

    m_lastRequestTime = millis();

    WiFiClientSecure client;

    HTTPClient http;

    Serial.println();
    Serial.println("========== GEOLINKER REQUEST ==========");

    Serial.println(payload);

    Serial.println("========================================");

    if (!beginHTTP(
            http,
            client,
            m_endpoint))
    {
        m_busy = false;

        m_failureCount++;

        return false;
    }

    Serial.println(
        "[INFO] Cloud: Sending POST request..."
    );

    int httpCode = http.POST(payload);

    m_lastHTTPCode = httpCode;

    Serial.println();
    Serial.println("========== GEOLINKER RESPONSE ==========");

    Serial.print("HTTP CODE: ");
    Serial.println(httpCode);

    if (httpCode > 0)
    {
        String response = http.getString();

        Serial.println();

        if (response.length() > 0)
        {
            Serial.println(response);
        }
        else
        {
            Serial.println("(empty response body)");
        }

        Serial.println(
            "========================================"
        );

        if (
            httpCode >= 200 &&
            httpCode < 300
        )
        {
            Serial.println(
                "[OK] Cloud: GeoLinker upload successful"
            );

            m_failureCount = 0;

            m_lastSuccessTime = millis();

            m_busy = false;

            http.end();

            client.stop();

            return true;
        }

        Serial.print(
            "[WARN] Cloud: Server returned HTTP "
        );

        Serial.println(httpCode);
    }
    else
    {
        Serial.println(
            "(empty response body)"
        );

        Serial.println(
            "========================================"
        );

        Serial.print(
            "[WARN] Cloud: HTTP transport error: "
        );

        Serial.println(
            http.errorToString(httpCode)
        );
    }

    http.end();

    client.stop();

    m_failureCount++;

    m_busy = false;

    return false;
}


// ============================================================
// SEND LOCATION
// ============================================================

bool CloudAPIClient::sendLocation(
    double latitude,
    double longitude,
    float speed,
    float battery,
    float altitude,
    float heading,
    float temperature,
    float humidity,
    int signalStrength
)
{
    if (!m_ready)
    {
        Serial.println(
            "[WARN] Cloud: client not ready"
        );

        return false;
    }

    if (!isWiFiAvailable())
    {
        Serial.println(
            "[WARN] Cloud: WiFi unavailable"
        );

        return false;
    }

    Serial.println(
        "[INFO] Cloud: Uploading GPS location"
    );

    Serial.print(
        "[INFO] Cloud: Lat="
    );

    Serial.print(latitude, 6);

    Serial.print(
        " Lon="
    );

    Serial.print(longitude, 6);

    Serial.print(
        " Speed="
    );

    Serial.print(speed, 1);

    Serial.println(
        " km/h"
    );

    String payload = buildGPSPayload(
        latitude,
        longitude,
        speed,
        battery,
        altitude,
        heading,
        temperature,
        humidity,
        signalStrength
    );

    if (payload.length() == 0)
    {
        Serial.println(
            "[WARN] Cloud: payload generation failed"
        );

        return false;
    }

    Serial.print(
        "[INFO] Cloud: Payload length = "
    );

    Serial.println(payload.length());

    return processWiFiTransmission(
        payload
    );
}


// ============================================================
// GET LAST HTTP CODE
// ============================================================

int CloudAPIClient::getLastHTTPCode() const
{
    return m_lastHTTPCode;
}


// ============================================================
// GET FAILURE COUNT
// ============================================================

uint32_t CloudAPIClient::getFailureCount() const
{
    return m_failureCount;
}