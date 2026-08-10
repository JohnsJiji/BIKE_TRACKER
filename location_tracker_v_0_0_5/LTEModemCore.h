/*
--------------------------------------------------
R15 Guardian Firmware
Module  : LTE Modem Core Controller - Header
Version : 0.5.9
--------------------------------------------------
*/

#ifndef LTE_MODEM_CORE_H
#define LTE_MODEM_CORE_H

#include <Arduino.h>
#include "Config.h"
#include "PinConfig.h"
#include "Logger.h"

namespace R15Modem 
{
    enum class PowerState : uint8_t 
    {
        POWER_OFF = 0,
        POWERING_ON,
        POWER_ON,
        POWERING_OFF,
        FAILED
    };
}

class LTEModemCore 
{
public:
    LTEModemCore();

    bool begin();
    void update();
    void shutdown();

    bool sendATCommand(const String& cmd, String& response, uint32_t timeoutMs = 1000);
    
    // Added production real-time passthrough method signature
    void bridgePassthrough();

    bool isPoweredOn() const;
    String getIMEI() const;
    R15Modem::PowerState getPowerState() const;

private:
    void pulsePwrKey();
    bool verifyModuleCommunication();
    bool executeBaseConfiguration();

private:
    bool m_initialized;
    R15Modem::PowerState m_powerState;
    String m_imei;
    unsigned long m_bootTimer;

    static constexpr uint32_t BOOT_TIMEOUT_MS = 6000;
    static constexpr uint32_t PWRKEY_PULSE_DURATION_MS = 600;
};

extern LTEModemCore lteModemCore;

#endif // LTE_MODEM_CORE_H
