/*
--------------------------------------------------
R15 Guardian Firmware
Module  : LTE Network Data Stack - Implementation
Version : 0.5.4
--------------------------------------------------
*/

#include "LTEDataManager.h"

LTEDataManager lteDataManager;

LTEDataManager::LTEDataManager()
{
    m_active = false;
    m_lastScanTick = 0;
}

bool LTEDataManager::begin()
{
    logger.info("LTE Data Stack: Standby mode activated (Waiting for SIM Card)");
    m_active = true;
    return true;
}

void LTEDataManager::update()
{
    // Keeping cellular background polling completely inactive while no SIM is running
    m_metrics.state = R15Modem::NetworkState::DISCONNECTED;
    m_metrics.provider = "NO_SIM";
    m_metrics.rssidBm = -113;
}

bool LTEDataManager::isConnected() const { return false; }
R15Modem::CellularMetrics LTEDataManager::getNetworkMetrics() const { return m_metrics; }
