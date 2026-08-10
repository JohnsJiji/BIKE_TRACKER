#include "WiFiScanner.h"
#include "Logger.h"

WiFiScanner wifiScanner;

WiFiScanner::WiFiScanner()
    : initialized(false), scanning(false), complete(false), scanResultCount(0), state(WiFiScanState::IDLE) {}

bool WiFiScanner::begin() {
    if (initialized) return true;
    clearResults();
    initialized = true;
    logger.info("WiFi Scanner: ready");
    return true;
}

void WiFiScanner::update() {
    if (!initialized || !scanning) return;
    const int16_t result = WiFi.scanComplete();
    if (result == WIFI_SCAN_RUNNING) return;

    if (result < 0) {
        scanning = false;
        complete = false;
        scanResultCount = 0;
        state = WiFiScanState::FAILED;
        WiFi.scanDelete();
        logger.warn("WiFi Scanner: scan failed");
        return;
    }

    processResults(result);
    WiFi.scanDelete();
    scanning = false;
    complete = true;
    state = WiFiScanState::COMPLETE;
    logger.info("WiFi Scanner: scan complete, results=" + String(scanResultCount));
}

bool WiFiScanner::startScan() {
    if (!initialized || scanning) return false;
    if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);

    clearResults();
    const int16_t result = WiFi.scanNetworks(true, true);
    if (result == WIFI_SCAN_FAILED) {
        state = WiFiScanState::FAILED;
        return false;
    }

    scanning = true;
    complete = false;
    state = WiFiScanState::RUNNING;
    return true;
}

void WiFiScanner::cancelScan() {
    if (!scanning) return;
    WiFi.scanDelete();
    scanning = false;
    complete = false;
    scanResultCount = 0;
    state = WiFiScanState::IDLE;
}

bool WiFiScanner::isScanning() const { return scanning; }
bool WiFiScanner::isComplete() const { return complete && state == WiFiScanState::COMPLETE; }
bool WiFiScanner::hasResults() const { return scanResultCount > 0; }
WiFiScanState WiFiScanner::getState() const { return state; }
uint8_t WiFiScanner::getResultCount() const { return scanResultCount; }

bool WiFiScanner::getResult(uint8_t index, R15Network::ScanResult& result) const {
    if (index >= scanResultCount) return false;
    result = results[index];
    return true;
}

const R15Network::ScanResult* WiFiScanner::getResults() const { return results; }

void WiFiScanner::clearResults() {
    if (scanning) cancelScan();
    WiFi.scanDelete();
    for (uint8_t i = 0; i < WIFI_SCANNER_MAX_RESULTS; ++i) results[i] = R15Network::ScanResult();
    scanResultCount = 0;
    complete = false;
    state = WiFiScanState::IDLE;
}

void WiFiScanner::clear() { clearResults(); }

void WiFiScanner::processResults(int16_t count) {
    const uint8_t limit = static_cast<uint8_t>(min<int16_t>(count, WIFI_SCANNER_MAX_RESULTS));
    scanResultCount = limit;

    for (uint8_t i = 0; i < limit; ++i) {
        results[i].ssid = WiFi.SSID(i);
        results[i].rssi = WiFi.RSSI(i);
        results[i].channel = static_cast<uint8_t>(WiFi.channel(i));
        results[i].security = getSecurityType(WiFi.encryptionType(i));
        results[i].hidden = WiFi.SSID(i).isEmpty();
    }
}

R15Network::Security WiFiScanner::getSecurityType(wifi_auth_mode_t encryption) const {
    switch (encryption) {
        case WIFI_AUTH_OPEN: return R15Network::Security::OPEN;
        case WIFI_AUTH_WEP: return R15Network::Security::WEP;
        case WIFI_AUTH_WPA_PSK: return R15Network::Security::WPA;
        case WIFI_AUTH_WPA2_PSK:
        case WIFI_AUTH_WPA_WPA2_PSK: return R15Network::Security::WPA2;
        case WIFI_AUTH_WPA3_PSK:
        case WIFI_AUTH_WPA2_WPA3_PSK: return R15Network::Security::WPA3;
        default: return R15Network::Security::UNKNOWN;
    }
}
