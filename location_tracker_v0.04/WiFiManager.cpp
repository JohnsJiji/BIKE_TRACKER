
#include "WiFiManager.h"

//==================================================
// Global Instance
//==================================================

WiFiManager wifiManager;


//==================================================
// Constructor
//==================================================

WiFiManager::WiFiManager()
{
    ready = false;

    status.mode =
        R15Network::Mode::NONE;

    status.state =
        R15Network::State::IDLE;
}


//==================================================
// Begin
//==================================================

bool WiFiManager::begin()
{
    if (ready)
    {
        return true;
    }

    logger.info(
        "WiFi Manager: begin"
    );


    //--------------------------------------------------
    // Persistent storage
    //--------------------------------------------------

    if (!wifiStorage.begin())
    {
        logger.warn(
            "WiFi Manager: WiFiStorage failed"
        );

        return false;
    }


    //--------------------------------------------------
    // Station manager
    //--------------------------------------------------

    if (!stationManager.begin())
    {
        logger.warn(
            "WiFi Manager: Station Manager failed"
        );

        return false;
    }


    //--------------------------------------------------
    // AP manager
    //--------------------------------------------------

    if (!apManager.begin())
    {
        logger.warn(
            "WiFi Manager: AP Manager failed"
        );

        return false;
    }


    //--------------------------------------------------
    // WiFi scanner
    //--------------------------------------------------

    if (!wifiScanner.begin())
    {
        logger.warn(
            "WiFi Manager: WiFi Scanner failed"
        );

        return false;
    }


    //--------------------------------------------------
    // Manager ready
    //--------------------------------------------------

    ready = true;


    //--------------------------------------------------
    // Automatically connect using stored credentials
    //--------------------------------------------------

    R15Network::Credentials credentials;

    if (wifiStorage.loadCredentials(credentials))
    {
        if (!credentials.ssid.isEmpty())
        {
            logger.info(
                "Stored WiFi credentials found"
            );

            logger.info(
                "Auto connecting to " +
                credentials.ssid
            );

            stationManager.connect(
                credentials.ssid,
                credentials.password
            );
        }
        else
        {
            logger.info(
                "Stored WiFi SSID is empty"
            );
        }
    }
    else
    {
        logger.info(
            "No stored WiFi credentials"
        );
    }


    //--------------------------------------------------
    // Initial combined status
    //--------------------------------------------------

    updateStatus();


    logger.info(
        "WiFi Manager: ready"
    );

    return true;
}


//==================================================
// Update
//==================================================

void WiFiManager::update()
{
    if (!ready)
    {
        return;
    }


    //--------------------------------------------------
    // Update station
    //--------------------------------------------------

    stationManager.update();


    //--------------------------------------------------
    // Update AP
    //--------------------------------------------------

    apManager.update();


    //--------------------------------------------------
    // Update scanner
    //--------------------------------------------------

    wifiScanner.update();


    //--------------------------------------------------
    // Update combined status
    //--------------------------------------------------

    updateStatus();
}


//==================================================
// Stop
//==================================================

void WiFiManager::stop()
{
    if (!ready)
    {
        return;
    }


    //--------------------------------------------------
    // Stop scanner first
    //--------------------------------------------------

    wifiScanner.cancelScan();
    wifiScanner.clear();


    //--------------------------------------------------
    // Disconnect station
    //--------------------------------------------------

    stationManager.disconnect();


    //--------------------------------------------------
    // Stop AP
    //--------------------------------------------------

    apManager.stop();


    //--------------------------------------------------
    // Close storage
    //--------------------------------------------------

    wifiStorage.end();


    //--------------------------------------------------
    // Reset manager
    //--------------------------------------------------

    ready = false;

    status.mode =
        R15Network::Mode::NONE;

    status.state =
        R15Network::State::IDLE;

    status.station =
        R15Network::StationInfo();

    status.accessPoint =
        R15Network::APInfo();
}


//==================================================
// Station Connect
//==================================================

bool WiFiManager::connect()
{
    if (!ready)
    {
        return false;
    }

    bool result =
        stationManager.connect();

    updateStatus();

    return result;
}


//==================================================
// Station Connect With Credentials
//==================================================

bool WiFiManager::connect(
    const String &ssid,
    const String &password
)
{
    if (!ready)
    {
        return false;
    }

    bool result =
        stationManager.connect(
            ssid,
            password
        );

    updateStatus();

    return result;
}


//==================================================
// Disconnect
//==================================================

void WiFiManager::disconnect()
{
    if (!ready)
    {
        return;
    }

    stationManager.disconnect();

    updateStatus();
}


//==================================================
// Is Connected
//==================================================

bool WiFiManager::isConnected() const
{
    return stationManager.isConnected();
}


//==================================================
// Start AP
//==================================================

bool WiFiManager::startAP()
{
    if (!ready)
    {
        return false;
    }

    bool result =
        apManager.start();

    updateStatus();

    return result;
}


//==================================================
// Start AP With Credentials
//==================================================

bool WiFiManager::startAP(
    const String &ssid,
    const String &password
)
{
    if (!ready)
    {
        return false;
    }

    bool result =
        apManager.start(
            ssid,
            password
        );

    updateStatus();

    return result;
}


//==================================================
// Stop AP
//==================================================

void WiFiManager::stopAP()
{
    if (!ready)
    {
        return;
    }

    apManager.stop();

    updateStatus();
}


//==================================================
// Is AP Running
//==================================================

bool WiFiManager::isAPRunning() const
{
    return apManager.isRunning();
}


//==================================================
// Start WiFi Scan
//==================================================

bool WiFiManager::startScan()
{
    if (!ready)
    {
        return false;
    }

    return wifiScanner.startScan();
}


//==================================================
// Cancel WiFi Scan
//==================================================

void WiFiManager::cancelScan()
{
    if (!ready)
    {
        return;
    }

    wifiScanner.cancelScan();
}


//==================================================
// Is Scanning
//==================================================

bool WiFiManager::isScanning() const
{
    if (!ready)
    {
        return false;
    }

    return wifiScanner.isScanning();
}


//==================================================
// Is Scan Complete
//==================================================

bool WiFiManager::isScanComplete() const
{
    if (!ready)
    {
        return false;
    }

    return wifiScanner.isComplete();
}


//==================================================
// Has Scan Results
//==================================================

bool WiFiManager::hasScanResults() const
{
    if (!ready)
    {
        return false;
    }

    return wifiScanner.hasResults();
}


//==================================================
// Scan State
//==================================================

WiFiScanState
WiFiManager::getScanState() const
{
    if (!ready)
    {
        return WiFiScanState::IDLE;
    }

    return wifiScanner.getState();
}


//==================================================
// Scan Result Count
//==================================================

uint8_t
WiFiManager::getScanResultCount() const
{
    if (!ready)
    {
        return 0;
    }

    return wifiScanner.getResultCount();
}


//==================================================
// Get Single Scan Result
//==================================================

bool WiFiManager::getScanResult(
    uint8_t index,
    R15Network::ScanResult &result
) const
{
    if (!ready)
    {
        return false;
    }

    return wifiScanner.getResult(
        index,
        result
    );
}


//==================================================
// Get All Scan Results
//==================================================

const R15Network::ScanResult *
WiFiManager::getScanResults() const
{
    if (!ready)
    {
        return nullptr;
    }

    return wifiScanner.getResults();
}


//==================================================
// Clear Scan Results
//==================================================

void WiFiManager::clearScanResults()
{
    if (!ready)
    {
        return;
    }

    wifiScanner.clearResults();
}


//==================================================
// Get Status
//==================================================

R15Network::Status
WiFiManager::getStatus() const
{
    return status;
}


//==================================================
// Get Mode
//==================================================

R15Network::Mode
WiFiManager::getMode() const
{
    return status.mode;
}


//==================================================
// Get State
//==================================================

R15Network::State
WiFiManager::getState() const
{
    return status.state;
}


//==================================================
// Update Combined Status
//==================================================

void WiFiManager::updateStatus()
{
    //--------------------------------------------------
    // Get subsystem states
    //--------------------------------------------------

    bool staConnected =
        stationManager.isConnected();

    bool staConnecting =
        stationManager.isConnecting();

    bool apRunning =
        apManager.isRunning();


    //--------------------------------------------------
    // Mode
    //--------------------------------------------------

    if (staConnected && apRunning)
    {
        status.mode =
            R15Network::Mode::AP_STATION;
    }
    else if (staConnected)
    {
        status.mode =
            R15Network::Mode::STATION;
    }
    else if (apRunning)
    {
        status.mode =
            R15Network::Mode::ACCESS_POINT;
    }
    else
    {
        status.mode =
            R15Network::Mode::NONE;
    }


    //--------------------------------------------------
    // State
    //
    // Scanner state is intentionally NOT placed here.
    //
    // R15Network::State describes network/STA state.
    // WiFiScanState independently describes scanning.
    //--------------------------------------------------

    if (staConnected)
    {
        status.state =
            R15Network::State::CONNECTED;
    }
    else if (staConnecting)
    {
        status.state =
            R15Network::State::CONNECTING;
    }
    else
    {
        status.state =
            R15Network::State::IDLE;
    }


    //--------------------------------------------------
    // Station information
    //--------------------------------------------------

    status.station =
        stationManager.getInfo();


    //--------------------------------------------------
    // AP information
    //--------------------------------------------------

    status.accessPoint =
        apManager.getInfo();
}
