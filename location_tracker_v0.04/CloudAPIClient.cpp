/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Cloud API HTTP Client - Implementation (Part 1)
Version : 1.2.0
--------------------------------------------------
*/

#include "CloudAPIClient.h"

CloudAPIClient cloudAPIClient;

CloudAPIClient::CloudAPIClient()
{
    m_initialized = false;
    m_transmitCount = 0;
    m_lastTickTime = 0;
    m_lteNetworkAttached = false;
    m_lteBearerOpen = false;
}

bool CloudAPIClient::begin()
{
    logger.info("Cloud Client: Smart Multi-Path Network Router online");
    m_initialized = true;
    return true;
}

void CloudAPIClient::update()
{
    if (!m_initialized) return;
    unsigned long now = millis();

    if (now - m_lastTickTime >= STREAM_INTERVAL_MS)
    {
        m_lastTickTime = now;
        R15Modem::SpatialData currentGPS = gnssManager.getCoords();
        R15Analytics::VehicleMetrics dynamics = telemetryAnalyzer.getMetrics();

        // Guard link transmission until the satellite core registers a valid 3D solution coordinate block
        if (!currentGPS.hasFix) return;

        //--------------------------------------------------
        // Construct Optimized JSON Array Payload String Block
        //--------------------------------------------------
        String body;
        body.reserve(384);
        body += F("{\"device_id\":\""); body += "9b1ae60049becd4597f0aa170754bdd2";//DEVICE_ID;
        body += F("\",\"timestamp\":[\""); body += String(now);
        body += F("\"],\"lat\":[");       body += String(currentGPS.latitude, 6);
        body += F("],\"long\":[");       body += String(currentGPS.longitude, 6);
        body += F("],\"speed\":[");      body += String(dynamics.speedKmh, 1);
        body += F("],\"battery\":[100],\"payload\":[{\"altitude\":0.0}]}"); // Altitude payload block index mapped cleanly

        //--------------------------------------------------
        // Path Priority Evaluation Selection Loops
        //--------------------------------------------------
        if (WiFi.status() == WL_CONNECTED)
        {
            // PRIORITY 1: Local Wi-Fi router connectivity is online. Dispatch packet via internal radio socket channels.
            processWiFiTransmission(body);
        }
        else if (lteModemCore.isPoweredOn())
        {
            // PRIORITY 2: Wi-Fi dropped. Seamlessly fall back to autonomous 4G LTE cellular data pipeline routing.
            processLteTransmission(body);
        }
        else
        {
            logger.warn("Cloud Client: Sync skipped. No available active hardware transport channels online.");
        }
    }
}

void CloudAPIClient::processWiFiTransmission(const String& payload)
{
    logger.info("Cloud Client: Routing frame via Wi-Fi infrastructure channel...");
    HTTPClient http;
    
    http.begin(CIRCUIT_DIGEST_ENDPOINT);
    http.addHeader(F("Content-Type"), F("application/json"));
    
    // Bind Bearer Token Authorization Credentials
    String authHeader = F("Bearer ");
    authHeader += CIRCUIT_DIGEST_API_KEY;
    http.addHeader(F("Authorization"), authHeader);

    int httpCode = http.POST(payload);

    if (httpCode == 200 || httpCode == 201)
    {
        m_transmitCount++;
        logger.info("CircuitDigest WiFi Sync: Sent! Server Code: 200. Syncs: " + String(m_transmitCount));
    }
    else
    {
        logger.warn("CircuitDigest WiFi Sync Error: Server Response HTTP Code: " + String(httpCode));
    }
    http.end();
}
/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Cloud API HTTP Client - Implementation (Part 2)
Version : 1.2.0
--------------------------------------------------
*/

void CloudAPIClient::processLteTransmission(const String& payload)
{
    if (!checkLteReadyState()) return;
    logger.info("Cloud Client: Routing frame via 4G LTE Cellular Modem carrier...");

    String response;

    // Open active hardware HTTP framework paths inside the SIM7670G chip firmware
    lteModemCore.sendATCommand("AT+HTTPINIT", response, 400);
    lteModemCore.sendATCommand("AT+HTTPPARA=\"CID\",1", response, 400);
    lteModemCore.sendATCommand("AT+HTTPPARA=\"URL\",\"" + String(CIRCUIT_DIGEST_ENDPOINT) + "\"", response, 500);
    lteModemCore.sendATCommand("AT+HTTPPARA=\"CONTENT\",\"application/json\"", response, 400);
    
    // Inject Bearer Header parameters into the module parameter registries
    lteModemCore.sendATCommand("AT+HTTPPARA=\"USERHEADER\",\"Authorization: Bearer " + String(CIRCUIT_DIGEST_API_KEY) + "\"", response, 500);

    // Stream the raw payload strings into the module RAM cache register
    if (lteModemCore.sendATCommand("AT+HTTPDATA=" + String(payload.length()) + ",3000", response, 500))
    {
        delay(50);
        lteModemCore.sendATCommand(payload, response, 1000); // Relay raw string bytes
        
        // Execute active HTTP POST transmission call block
        if (lteModemCore.sendATCommand("AT+HTTPACTION=1", response, 4000))
        {
            if (response.indexOf(",200") != -1 || response.indexOf(",201") != -1)
            {
                m_transmitCount++;
                logger.info("CircuitDigest LTE Sync: Sent! Server Code: 200. Total syncs: " + String(m_transmitCount));
            }
            else
            {
                logger.warn("CircuitDigest LTE Alert: Action finished but server rejected code parameters.");
            }
        }
    }

    lteModemCore.sendATCommand("AT+HTTPTERM", response, 400); // Close session socket lanes safely
}

bool CloudAPIClient::checkLteReadyState()
{
    String response;
    
    // 1. If not registered on cell towers, attempt attachment check loop verification
    if (!m_lteNetworkAttached)
    {
        if (lteModemCore.sendATCommand("AT+CGREG?", response, 400))
        {
            if (response.indexOf(",1") != -1 || response.indexOf(",5") != -1)
            {
                m_lteNetworkAttached = true;
            }
        }
    }

    if (!m_lteNetworkAttached) return false;

    // 2. If registered on towers but data bearer context is closed, ignite the carrier APN profile
    if (!m_lteBearerOpen)
    {
        lteModemCore.sendATCommand("AT+SAPBR=3,1,\"Contype\",\"GPRS\"", response, 400);
        lteModemCore.sendATCommand("AT+SAPBR=3,1,\"APN\",\"" + String(CELLULAR_CARRIER_APN) + "\"", response, 400);
        
        if (lteModemCore.sendATCommand("AT+SAPBR=1,1", response, 1200))
        {
            m_lteBearerOpen = true;
        }
    }

    return m_lteBearerOpen;
}

R15Cloud::RouteMode CloudAPIClient::getActiveRouteMode() const
{
    if (WiFi.status() == WL_CONNECTED)  return R15Cloud::RouteMode::VIA_WIFI;
    if (m_lteBearerOpen)               return R15Cloud::RouteMode::VIA_LTE;
    return R15Cloud::RouteMode::OFFLINE;
}

uint32_t CloudAPIClient::getSuccessfulTransmissionsCount() const { return m_transmitCount; }
