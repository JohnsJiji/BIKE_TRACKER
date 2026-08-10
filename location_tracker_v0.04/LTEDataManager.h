/*
--------------------------------------------------
R15 Guardian Firmware
Module  : LTE Network Data Stack - Header
Version : 0.5.0
--------------------------------------------------
*/

#ifndef LTE_DATA_MANAGER_H
#define LTE_DATA_MANAGER_H

#include <Arduino.h>
#include "LTEModemCore.h"
#include "Logger.h"

namespace R15Modem 
{
    enum class NetworkState : uint8_t 
    {
        DISCONNECTED = 0,
        ATTACHING,
        CONNECTED,
        FAULT
    };

    struct CellularMetrics 
    {
        NetworkState state = NetworkState::DISCONNECTED;
        String provider = "SEARCHING";
        int16_t rssidBm = -113;
    };
}

class LTEDataManager 
{
public:
    LTEDataManager();

    bool begin();
    void update();

    bool isConnected() const;
    R15Modem::CellularMetrics getNetworkMetrics() const;

private:
    void queryCarrierOperator();
    void querySignalStrength();

private:
    bool m_active;
    R15Modem::CellularMetrics m_metrics;
    unsigned long m_lastScanTick;

    static constexpr uint32_t REFRESH_RATE_MS = 7000;
};

extern LTEDataManager lteDataManager;

#endif // LTE_DATA_MANAGER_H
