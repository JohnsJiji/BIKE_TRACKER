#include "WiFiManager.h"
#include "Logger.h"

WiFiManager wifiManager;

WiFiManager::WiFiManager() : ready(false) {}

bool WiFiManager::begin()
{
    if (ready)
        return true;

    logger.info("WiFi Manager: begin");

    if (!wifiStorage.begin())
        return false;

    if (!wifiEvents.begin())
        return false;

    if (!stationManager.begin())
    {
        wifiEvents.end();
        wifiStorage.end();
        return false;
    }

    if (!apManager.begin())
    {
        wifiEvents.end();
        wifiStorage.end();
        return false;
    }

    if (!wifiScanner.begin())
    {
        wifiEvents.end();
        wifiStorage.end();
        return false;
    }

    ready = true;

    updateStatus();

    R15Network::Credentials c;

    if (wifiStorage.loadCredentials(c) &&
        !c.ssid.isEmpty())
    {
        stationManager.connect(
            c.ssid,
            c.password
        );
    }

    logger.info("WiFi Manager: ready");

    return true;
}

bool WiFiManager::isReady() const
{
    return ready;
}

bool WiFiManager::stationHasIP() const
{
    return ready && wifiEvents.stationGotIP();
}

uint32_t WiFiManager::getStationConnectCount() const
{
    return ready
        ? wifiEvents.stationConnectCount()
        : 0;
}

uint32_t WiFiManager::getStationDisconnectCount() const
{
    return ready
        ? wifiEvents.stationDisconnectCount()
        : 0;
}

void WiFiManager::update() {
    if (!ready) return;
    stationManager.update();
    apManager.update();
    wifiScanner.update();
    updateStatus();
}

void WiFiManager::stop()
{
    if (!ready)
        return;

    wifiScanner.cancelScan();

    stationManager.disconnect();

    apManager.stop();

    wifiEvents.end();

    wifiStorage.end();

    ready = false;

    status = R15Network::Status();
}

bool WiFiManager::connect() { return ready && stationManager.connect(); }
bool WiFiManager::connect(const String& ssid, const String& password) {
    if (!ready) return false;
    R15Network::Credentials c;
    c.ssid = ssid;
    c.password = password;
    c.valid = !ssid.isEmpty();
    if (!wifiStorage.saveCredentials(c)) return false;
    return stationManager.connect(ssid, password);
}
void WiFiManager::disconnect() { if (ready) stationManager.disconnect(); }
bool WiFiManager::isConnected() const { return ready && stationManager.isConnected(); }

bool WiFiManager::startAP() { return ready && apManager.start(); }
bool WiFiManager::startAP(const String& ssid, const String& password) { return ready && apManager.start(ssid, password); }
void WiFiManager::stopAP() { if (ready) apManager.stop(); }
bool WiFiManager::isAPRunning() const { return ready && apManager.isRunning(); }

bool WiFiManager::startScan() { return ready && wifiScanner.startScan(); }
void WiFiManager::cancelScan() { if (ready) wifiScanner.cancelScan(); }
bool WiFiManager::isScanning() const { return ready && wifiScanner.isScanning(); }
bool WiFiManager::isScanComplete() const { return ready && wifiScanner.isComplete(); }
bool WiFiManager::hasScanResults() const { return ready && wifiScanner.hasResults(); }
WiFiScanState WiFiManager::getScanState() const { return ready ? wifiScanner.getState() : WiFiScanState::IDLE; }
uint8_t WiFiManager::getScanResultCount() const { return ready ? wifiScanner.getResultCount() : 0; }
bool WiFiManager::getScanResult(uint8_t index, R15Network::ScanResult& result) const { return ready && wifiScanner.getResult(index, result); }
const R15Network::ScanResult* WiFiManager::getScanResults() const { return ready ? wifiScanner.getResults() : nullptr; }
void WiFiManager::clearScanResults() { if (ready) wifiScanner.clearResults(); }

R15Network::Status WiFiManager::getStatus() const { return status; }
R15Network::Mode WiFiManager::getMode() const { return status.mode; }
R15Network::State WiFiManager::getState() const { return status.state; }

void WiFiManager::updateStatus() {
    const bool sta = stationManager.isConnected();
    const bool connecting = stationManager.isConnecting();
    const bool ap = apManager.isRunning();

    if (sta && ap) status.mode = R15Network::Mode::AP_STATION;
    else if (sta) status.mode = R15Network::Mode::STATION;
    else if (ap) status.mode = R15Network::Mode::ACCESS_POINT;
    else status.mode = R15Network::Mode::NONE;

    if (sta) status.state = R15Network::State::CONNECTED;
    else if (connecting) status.state = R15Network::State::CONNECTING;
    else status.state = stationManager.getState();

    status.station = stationManager.getInfo();
    status.accessPoint = apManager.getInfo();
}
