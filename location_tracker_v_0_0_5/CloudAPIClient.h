#ifndef CLOUD_API_CLIENT_H
#define CLOUD_API_CLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

class CloudAPIClient
{
public:

    CloudAPIClient();

    bool begin();
    bool update();

    // Compatibility functions used by TelemetryAnalyzer
    bool isReady() const;
    bool isWiFiAvailable() const;

    bool sendLocation(
        double latitude,
        double longitude,
        float speed,
        float battery = 85.0f,
        float altitude = 0.0f,
        float heading = 0.0f,
        float temperature = 25.0f,
        float humidity = 60.0f,
        int signalStrength = 0
    );

    int getLastHTTPCode() const;
    uint32_t getFailureCount() const;

private:

    bool beginHTTP(
        HTTPClient &http,
        WiFiClientSecure &client,
        const String &url
    );

    String buildGPSPayload(
        double latitude,
        double longitude,
        float speed,
        float battery,
        float altitude,
        float heading,
        float temperature,
        float humidity,
        int signalStrength
    );

    bool processWiFiTransmission(
        const String &payload
    );

    String getTimestamp();

private:

    bool m_ready;
    bool m_busy;

    String m_deviceID;
    String m_apiKey;
    String m_endpoint;

    int m_lastHTTPCode;

    uint32_t m_lastRequestTime;
    uint32_t m_lastSuccessTime;

    uint32_t m_failureCount;

    uint32_t m_lastUploadTime;
};

extern CloudAPIClient cloudAPIClient;

#endif