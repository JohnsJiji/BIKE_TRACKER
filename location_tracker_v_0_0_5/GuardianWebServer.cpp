/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Guardian Web Server Implementation (Part 1)
Version : 0.6.7
Board   : Waveshare ESP32-S3 SIM7670G LTE V2
--------------------------------------------------
*/

#include "GuardianWebServer.h"
#include "GuardianWebPages.h"
#include "Logger.h"

#include "WiFiStorage.h"
#include "WiFiManager.h"
#include "LTEModemCore.h"
#include "LTEDataManager.h"
#include "GNSSManager.h"
#include "TripManager.h"
#include "TelemetryAnalyzer.h"
#include <SD_MMC.h>

GuardianWebServer guardianWebServer;

GuardianWebServer::GuardianWebServer()
    : server(WEB_PORT), running(false) {}

bool GuardianWebServer::begin()
{
    if (running) return true;

    if (!wifiManager.isAPRunning() && !wifiManager.isConnected())
    {
        Serial.println(F("[ERROR] WebServer: no network available"));
        return false;
    }

    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/wifi", HTTP_GET, [this]() { handleWiFi(); });
    server.on("/api/wifi/save", HTTP_POST, [this]() { handleWiFiSave(); });
    server.on("/api/wifi/clear", HTTP_POST, [this]() { handleWiFiClear(); });
    server.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
    
    server.on("/logs", HTTP_GET, [this]() { handleLogsView(); });
    server.on("/api/logs/ram", HTTP_GET, [this]() { handleApiLogsRam(); });

    server.on("/trips", HTTP_GET, [this]() { handleTripsPage(); });
    server.on("/api/trips/list", HTTP_GET, [this]() { handleApiTripsList(); });
    server.on("/api/trips/delete", HTTP_POST, [this]() { handleApiTripDelete(); });
    
    server.onNotFound([this]() { handleNotFound(); });

    server.begin();
    running = true;
    Serial.println(F("[OK] WebServer started"));
    return true;
}

void GuardianWebServer::update()
{
    if (!running) return;
    server.handleClient();
}

void GuardianWebServer::stop()
{
    if (!running) return;
    server.stop();
    running = false;
    Serial.println(F("[OK] WebServer stopped"));
}

bool GuardianWebServer::isRunning() const { return running; }
/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Guardian Web Server Implementation (Part 2)
Version : 0.6.7
--------------------------------------------------
*/

void GuardianWebServer::handleRoot()
{
    R15Network::Status status = wifiManager.getStatus();
    R15Modem::SpatialData coords = gnssManager.getCoords();
    R15Modem::CellularMetrics cell = lteDataManager.getNetworkMetrics();
    R15Analytics::VehicleMetrics dynamics = telemetryAnalyzer.getMetrics();

    String html;
    html.reserve(3600);

    html += F("<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>R15 Guardian</title>");
    html += F("<link rel='stylesheet' href='https://unpkg.com>");
    html += F("<script src='https://unpkg.com'></script>");
    
    html += FPSTR(HTTP_STYLE_TEMPLATE);
    html += F("</head><body><div class='card'><h1>R15 Guardian</h1><p>System Telemetry Board</p>");

    html += F("<h3>[GNSS Satellite Position]</h3>");
    html += F("<div class='row'><span class='label'>Satellite Lock:</span> <span id='satLock'>"); 
    html += coords.hasFix ? F("<span style='color:green;font-weight:bold;'>FIX OK</span>") : F("<span style='color:orange;'>SEARCHING...</span>"); 
    html += F("</div>");
    html += F("<div class='row'><span class='label'>Latitude:</span> <span id='lblLat'>"); html += String(coords.latitude, 6); html += F("</span></div>");
    html += F("<div class='row'><span class='label'>Longitude:</span> <span id='lblLon'>"); html += String(coords.longitude, 6); html += F("</span></div>");
    html += F("<div class='row'><span class='label'>Speed (Knots):</span> <span id='lblSpeed'>"); html += String(coords.speedKnots, 2); html += F("</span></div>");

    html += F("<div id='map'></div>");

    html += F("<h3>[Riding Dynamics Analyzer]</h3>");
    html += F("<div class='row'><span class='label'>Velocity Speed:</span> <span id='dynSpeed'>"); html += String(dynamics.speedKmh, 1); html += F(" km/h</span></div>");
    html += F("<div class='row'><span class='label'>Linear G-Force:</span> <span id='dynGForce'>"); html += String(dynamics.accelerationG, 3); html += F(" G</span></div>");
    html += F("<div class='row'><span class='label'>Current Ride State:</span> <span id='dynState' style='font-weight:bold;'>");
    if (dynamics.state == R15Analytics::BikeState::THEFT_ALARM)      html += F("<span style='color:red;'>THEFT ALARM</span>");
    else if (dynamics.state == R15Analytics::BikeState::HARD_BRAKE)   html += F("<span style='color:red;'>HARD BRAKING</span>");
    else if (dynamics.state == R15Analytics::BikeState::HARD_ACCEL)   html += F("<span style='color:orange;'>HARD ACCEL</span>");
    else if (dynamics.state == R15Analytics::BikeState::RIDING_NORMAL) html += F("<span style='color:green;'>RIDING</span>");
    else                                                              html += F("<span style='color:gray;'>PARKED</span>");
    html += F("</span></div>");

    html += F("<h3>[Active Trip Tracker]</h3>");
    html += F("<div class='row'><span class='label'>SD Logging Status:</span> "); 
    if(tripManager.isTrackingActive()) html += F("WRITING TO FILE"); 
    else                              html += F("STANDBY (WAITING FOR LOCK)"); 
    html += F("</div>");
    html += F("<div class='row'><span class='label'>Active Trip Log:</span> "); html += htmlEscape(tripManager.getActiveTripFileName()); html += F("</div>");
    html += F("<div class='row'><span class='label'>Points Written:</span> "); html += String(tripManager.getLoggedPointsCount()); html += F("</div>");

    html += F("<h3>[4G LTE Modem Profile]</h3>");
    html += F("<div class='row'><span class='label'>Cellular Status:</span> "); html += htmlEscape(cell.provider); html += F("</div>");
    html += F("<div class='row'><span class='label'>Signal Strength:</span> "); html += String(cell.rssidBm); html += F(" dBm</div>");

    html += F("<a class='button' href='/wifi'>Wi-Fi Configuration</a><a class='button' href='/trips'>SD Track Logs Portal</a><a class='button' href='/logs'>System Log Console</a>");

    html += F("<script>var map, marker;");
    html += F("function initMap(lat, lon, hasFix){");
    html += F("  if(!window.L) { document.getElementById('map').innerText='Offline Mode: Map script omitted.'; return; }");
    html += F("  map = L.map('map').setView([lat, lon], hasFix ? 16 : 2);");
    html += F("  L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',{maxZoom:19}).addTo(map);");
    html += F("  marker = L.marker([lat, lon]).addTo(map).bindPopup('R15 Asset Location').openPopup();");
    html += F("}");
    html += F("function pollStatus(){fetch('/api/status').then(r=>r.json()).then(d=>{");
    html += F("  document.getElementById('satLock').innerHTML = d.gnss.fix ? '<span style=\"color:green;font-weight:bold;\">FIX OK</span>' : '<span style=\"color:orange;\">SEARCHING...</span>';");
    html += F("  document.getElementById('lblLat').innerText = d.gnss.lat.toFixed(6);");
    html += F("  document.getElementById('lblLon').innerText = d.gnss.lon.toFixed(6);");
    html += F("  document.getElementById('lblSpeed').innerText = d.gnss.speed.toFixed(2);");
    html += F("  document.getElementById('dynSpeed').innerText = d.analytics.spd.toFixed(1) + ' km/h';");
    html += F("  document.getElementById('dynGForce').innerText = d.analytics.g.toFixed(3) + ' G';");
    html += F("  let sBox = document.getElementById('dynState');");
    html += F("  if(d.analytics.st === 5)      sBox.innerHTML = '<span style=\"color:red;\">THEFT ALARM</span>';");
    html += F("  else if(d.analytics.st === 4) sBox.innerHTML = '<span style=\"color:red;\">HARD BRAKING</span>';");
    html += F("  else if(d.analytics.st === 3) sBox.innerHTML = '<span style=\"color:orange;\">HARD ACCEL</span>';");
    html += F("  else if(d.analytics.st === 2) sBox.innerHTML = '<span style=\"color:green;\">RIDING</span>';");
    html += F("  else                          sBox.innerHTML = '<span style=\"color:gray;\">PARKED</span>';");
    html += F("  if(map && marker && d.gnss.fix){");
    html += F("    var pos = [d.gnss.lat, d.gnss.lon]; marker.setLatLng(pos); map.panTo(pos);");
    html += F("  }");
    html += F("}).catch(err=>{});}");
    html += F("window.onload = function(){ initMap("); html += String(coords.latitude, 6); html += F(","); html += String(coords.longitude, 6); html += F(","); html += String(coords.hasFix ? 1 : 0); html += F("); setInterval(pollStatus, 3000); };");
    html += F("</script></body></html>");

    server.send(200, "text/html", html);
}

void GuardianWebServer::handleWiFi()
{
    String storedSSID = wifiStorage.loadSSID();
    String storedHostname = wifiStorage.loadHostname();
    bool credentialsStored = wifiStorage.hasCredentials();

    String html;
    html.reserve(2500);

    html += F("<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Wi-Fi Configuration</title>");
    html += FPSTR(HTTP_STYLE_TEMPLATE);
    html += F("</head><body><div class='card'><h1>Wi-Fi Configuration</h1>");

    html += F("<div class='status'>");
    html += credentialsStored ? F("Stored Wi-Fi credentials: YES") : F("Stored Wi-Fi credentials: NO");
    html += F("</div>");

    html += F("<form method='POST' action='/api/wifi/save'><label>Wi-Fi SSID</label>");
    html += F("<input type='text' name='ssid' value='");
    html += htmlEscape(storedSSID);
    html += F("' placeholder='Enter Wi-Fi SSID' required>");
    
    html += F("<label>Wi-Fi Password</label><input type='password' name='password' placeholder='Enter Wi-Fi password'>");
    html += F("<label>Hostname</label><input type='text' name='hostname' value='");
    html += htmlEscape(storedHostname);
    html += F("' placeholder='r15-guardian'>");
    
    html += F("<button type='submit'>Save Wi-Fi Credentials</button></form>");

    html += F("<form method='POST' action='/api/wifi/clear'><button class='clear' type='submit'>Clear Stored Credentials</button></form>");
    html += F("<a class='back' href='/'>Back to Status</a></div></body></html>");

    server.send(200, "text/html", html);
}
/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Guardian Web Server Implementation (Part 3)
Version : 0.6.7
--------------------------------------------------
*/

void GuardianWebServer::handleWiFiSave()
{
    if (!wifiStorage.isReady())
    {
        server.send(500, "text/plain", "WiFi storage is not ready");
        return;
    }

    String ssid = server.arg("ssid");
    String password = server.arg("password");
    String hostname = server.arg("hostname");
    ssid.trim();
    hostname.trim();

    if (ssid.length() == 0)
    {
        server.send(400, "text/plain", "SSID cannot be empty");
        return;
    }

    R15Network::Credentials credentials;
    credentials.ssid = ssid;
    credentials.password = password;
    credentials.hostname = hostname;
    credentials.valid = true;

    if (!wifiStorage.saveCredentials(credentials))
    {
        server.send(500, "text/plain", "Failed to save Wi-Fi credentials");
        return;
    }

    String html;
    html.reserve(1500);
    html += F("<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><meta http-equiv='refresh' content='8;url=/'><title>Wi-Fi Saved</title>");
    html += FPSTR(HTTP_STYLE_TEMPLATE);
    html += F("</head><body><div class='card'><div class='ok'>Wi-Fi Credentials Saved</div><p>SSID:</p><strong>");
    html += htmlEscape(ssid);
    html += F("</strong>");
    html += F("<div class='info'><p>The Wi-Fi credentials have been successfully stored in ESP32 flash.</p><p>The Guardian will reboot automatically.</p><p>Please wait...</p></div></div></body></html>");

    server.send(200, "text/html", html);
    delay(3000);
    ESP.restart();
}

void GuardianWebServer::handleWiFiClear()
{
    if (!wifiStorage.isReady())
    {
        server.send(500, "text/plain", "WiFi storage is not ready");
        return;
    }

    if (!wifiStorage.clearCredentials())
    {
        server.send(500, "text/plain", "Failed to clear Wi-Fi credentials");
        return;
    }

    String html;
    html += F("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Wi-Fi Cleared</title></head><body><h1>Wi-Fi Credentials Cleared</h1><p>Stored Wi-Fi credentials have been removed from ESP32 flash.</p><p><a href='/wifi'>Back to Wi-Fi Setup</a></p></body></html>");
    server.send(200, "text/html", html);
}

void GuardianWebServer::handleStatus()
{
    R15Network::Status netStatus = wifiManager.getStatus();
    R15Modem::SpatialData coords = gnssManager.getCoords();
    R15Modem::CellularMetrics cell = lteDataManager.getNetworkMetrics();
    R15Analytics::VehicleMetrics dynamics = telemetryAnalyzer.getMetrics();
    
    String json;
    json.reserve(1700);

    json += F("{'mode':'");                    json += jsonEscape(getModeString(netStatus.mode));
    json += F("','state':'");                  json += jsonEscape(getStateString(netStatus.state));
    json += F("','station':{'connected':");   json += netStatus.station.connected ? F("true") : F("false");
    json += F(",'ssid':'");                   json += jsonEscape(netStatus.station.ssid);
    json += F("','ip':'");                     json += jsonEscape(netStatus.station.ip);
    json += F("','rssi':");                    json += String(netStatus.station.rssi);
    json += F(",'channel':");                  json += String(netStatus.station.channel);
    json += F("},'accessPoint':{'running':");  json += netStatus.accessPoint.running ? F("true") : F("false");
    json += F(",'ssid':'");                   json += jsonEscape(netStatus.accessPoint.ssid);
    json += F("','ip':'");                     json += jsonEscape(netStatus.accessPoint.ip);
    json += F("},'gnss':{'fix':");             json += coords.hasFix ? F("true") : F("false");
    json += F(",'lat':");                     json += String(coords.latitude, 6);
    json += F(",'lon':");                     json += String(coords.longitude, 6);
    json += F(",'speed':");                   json += String(coords.speedKnots, 2);
    json += F("},'analytics':{'spd':");        json += String(dynamics.speedKmh, 1);
    json += F(",'g':");                       json += String(dynamics.accelerationG, 3);
    json += F(",'st':");                      json += String(static_cast<uint8_t>(dynamics.state));
    json += F("},'trip':{'active':");         json += tripManager.isTrackingActive() ? F("true") : F("false");
    json += F(",'file':'");                   json += jsonEscape(tripManager.getActiveTripFileName());
    json += F("','points':");                 json += String(tripManager.getLoggedPointsCount());
    json += F("},'lte':{'provider':'");       json += jsonEscape(cell.provider);
    json += F("','rssi':");                    json += String(cell.rssidBm);
    json += F("}}");

    json.replace("'", "\"");
    server.send(200, "application/json", json);
}

void GuardianWebServer::handleNotFound()
{
    String path = server.uri();
    if (path.startsWith("/trips/") && SD_MMC.exists(path))
    {
        File downloadTarget = SD_MMC.open(path, FILE_READ);
        if (downloadTarget)
        {
            server.streamFile(downloadTarget, "text/csv");
            downloadTarget.close();
            return;
        }
    }
    server.send(404, "text/plain", "404 - Not Found");
}
/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Guardian Web Server Implementation (Part 4)
Version : 0.6.7
--------------------------------------------------
*/

void GuardianWebServer::handleLogsView()
{
    String html;
    html.reserve(2500);

    html += F("<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Console Logs</title>");
    html += FPSTR(HTTP_LOGS_STYLE);
    html += F("</head><body><div class='wrap'><h2>System Log Viewer</h2>");
    html += F("<div class='bar'><button class='btn' onclick='loadLogs()'>Refresh Console</button><a class='btn' style='background:#555' href='/'>Return to Home</a></div>");
    html += F("<div class='console' id='box'>Loading system events...</div></div>");
    
    // Fixed string syntax parsing error by unrolling Javascript template arrays cleanly
    html += F("<script>function loadLogs(){fetch('/api/logs/ram').then(r=>r.json()).then(arr=>{");
    html += F("const b=document.getElementById('box'); b.innerHTML='';");
    html += F("if(arr.length===0){b.innerHTML='No logs detected inside RAM matrix.';return;}");
    html += F("arr.forEach(e=>{const d=document.createElement('div'); d.className='ln '+e.lvl;");
    html += F("d.innerText='[' + e.tm + ' ms] [' + e.lvl + '] ' + e.msg; b.appendChild(d);});");
    html += F("b.scrollTop=b.scrollHeight;}).catch(err=>{document.getElementById('box').innerText='Failed to sync updates.';});}");
    html += F("window.onload=loadLogs; setInterval(loadLogs, 3000);</script></body></html>");

    server.send(200, "text/html", html);
}

void GuardianWebServer::handleApiLogsRam()
{
    String json = "[";
    uint16_t logCount = logger.getBufferedCount();
    
    for (uint16_t i = 0; i < logCount; i++)
    {
        Logger::LogEvent ev;
        if (logger.getBufferedEvent(i, ev))
        {
            if (i > 0) json += ",";
            json += "{";
            json += "'tm':" + String(ev.timestamp) + ",";
            
            String lvlStr = jsonEscape(logger.levelToString(ev.level));
            lvlStr.trim();
            json += "'lvl':'" + lvlStr + "',";
            
            json += "'msg':'" + jsonEscape(String(ev.message)) + "'";
            json += "}";
        }
    }
    json += "]";
    json.replace("'", "\"");
    server.send(200, "application/json", json);
}

void GuardianWebServer::handleTripsPage()
{
    String html;
    html.reserve(2500);

    html += F("<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>SD Track Logs</title>");
    html += FPSTR(HTTP_STYLE_TEMPLATE);
    html += FPSTR(HTTP_TRIPS_TEMPLATE);
    html += F("</head><body><div class='card' style='max-width:700px;'><h1>SD Card Trip Records</h1><p>Local trajectory storage logs</p>");
    html += F("<table><thead><tr><th>Log Reference</th><th>Size</th><th>Actions</th></tr></thead><tbody id='tripsBody'><tr><td colspan='3'>Scanning SD partition...</td></tr></tbody></table>");
    html += F("<a class='back' href='/'>Back to Dashboard</a></div>");
    
    html += F("<script>function fetchTrips(){fetch('/api/trips/list').then(r=>r.json()).then(arr=>{");
    html += F("const tbody=document.getElementById('tripsBody'); tbody.innerHTML='';");
    html += F("if(arr.length===0){tbody.innerHTML='<tr><td colspan=\"3\">No recorded track logs found on SD card.</td></tr>'; return;}");
    html += F("arr.forEach(file=>{const tr=document.createElement('tr');");
    html += F("tr.innerHTML='<td>' + file.name + '</td><td>' + file.size + ' Bytes</td><td><a class=\"action-btn dl-btn\" href=\"/trips/' + file.name + '\" download>Download</a><button class=\"action-btn del-btn\" onclick=\"deleteTrip(\'' + file.name + '\')\">Delete</button></td>';");
    html += F("tbody.appendChild(tr);});});}");
    html += F("function deleteTrip(name){if(confirm('Confirm permanent deletion of ' + name + '?')){");
    html += F("const f=new FormData(); f.append('name',name); fetch('/api/trips/delete',{method:'POST',body:f}).then(()=>fetchTrips());}}");
    html += F("window.onload=fetchTrips;</script></body></html>");

    server.send(200, "text/html", html);
}

void GuardianWebServer::handleApiTripsList()
{
    String json = "[";
    File dir = SD_MMC.open("/trips");
    if (dir && dir.isDirectory())
    {
        File file = dir.openNextFile();
        bool first = true;
        while (file)
        {
            if (!file.isDirectory())
            {
                if (!first) json += ",";
                first = false;
                json += "{'name':'" + jsonEscape(String(file.name())) + "','size':" + String(file.size()) + "}";
            }
            file = dir.openNextFile();
        }
    }
    json += "]";
    json.replace("'", "\"");
    server.send(200, "application/json", json);
}

void GuardianWebServer::handleApiTripDelete()
{
    String targetName = server.arg("name");
    targetName.trim();
    if (targetName.length() > 0)
    {
        String path = "/trips/" + targetName;
        if (SD_MMC.exists(path))
        {
            SD_MMC.remove(path);
            logger.info("Web Interface: Deleted trip log item: " + path);
            server.send(200, "text/plain", "OK");
            return;
        }
    }
    server.send(400, "text/plain", "BAD REQUEST");
}

String GuardianWebServer::getModeString(R15Network::Mode mode) const
{
    switch (mode)
    {
        case R15Network::Mode::NONE:         return "NONE";
        case R15Network::Mode::ACCESS_POINT: return "ACCESS_POINT";
        case R15Network::Mode::STATION:      return "STATION";
        case R15Network::Mode::AP_STATION:   return "AP_STATION";
    }
    return "UNKNOWN";
}

String GuardianWebServer::getStateString(R15Network::State state) const
{
    switch (state)
    {
        case R15Network::State::IDLE:         return "IDLE";
        case R15Network::State::STARTING:     return "STARTING";
        case R15Network::State::CONNECTING:   return "CONNECTING";
        case R15Network::State::CONNECTED:    return "CONNECTED";
        case R15Network::State::DISCONNECTED: return "DISCONNECTED";
        case R15Network::State::RECONNECTING: return "RECONNECTING";
        case R15Network::State::FAILED:       return "FAILED";
    }
    return "UNKNOWN";
}

String GuardianWebServer::htmlEscape(const String& input) const
{
    String output;
    output.reserve(input.length() + 8);
    for (size_t i = 0; i < input.length(); i++)
    {
        char c = input[i];
        switch (c)
        {
            case '&':  output += F("&amp;");  break;
            case '<':  output += F("&lt;");   break;
            case '>':  output += F("&gt;");   break;
            case '"':  output += F("&quot;"); break;
            case '\'': output += F("&#39;");  break;
            default:   output += c;           break;
        }
    }
    return output;
}

String GuardianWebServer::jsonEscape(const String& input) const
{
    String output;
    output.reserve(input.length() + 8);
    for (size_t i = 0; i < input.length(); i++)
    {
        char c = input[i];
        switch (c)
        {
            case '\"': output += F("\\\""); break;
            case '\\': output += F("\\\\"); break;
            case '\b': output += F("\\b");  break;
            case '\f': output += F("\\f");  break;
            case '\n': output += F("\\n");  break;
            case '\r': output += F("\\r");  break;
            case '\t': output += F("\\t");  break;
            default:   output += c;         break;
        }
    }
    return output;
}
