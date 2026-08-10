/*
--------------------------------------------------
R15 Guardian Firmware
Module  : LTE Modem Core Controller - Implementation
Version : 0.6.1
Board   : Waveshare ESP32-S3 SIM7670G LTE V2 (Live Output Mod)
--------------------------------------------------
*/

#include "LTEModemCore.h"

HardwareSerial ModemUART(1);
LTEModemCore lteModemCore;

LTEModemCore::LTEModemCore()
{
    m_initialized = false;
    m_powerState = R15Modem::PowerState::POWER_OFF;
    m_imei = "SIM_LESS_ACTIVE";
    m_bootTimer = 0;
}

bool LTEModemCore::begin()
{
    logger.info("LTE Core: Initializing pins and UART1 profile");
    
    pinMode(MODEM_PWRKEY, OUTPUT);
    digitalWrite(MODEM_PWRKEY, LOW);
    delay(100); 

    ModemUART.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);
    m_initialized = true;

    logger.info("LTE Core: Triggering hardware power pulse sequence...");
    m_powerState = R15Modem::PowerState::POWERING_ON;
    m_bootTimer = millis();
    
    pulsePwrKey();
    return true;
}

void LTEModemCore::pulsePwrKey()
{
    digitalWrite(MODEM_PWRKEY, HIGH);
    delay(1200); 
    digitalWrite(MODEM_PWRKEY, LOW);
    delay(500);  
}

void LTEModemCore::update()
{
    if (!m_initialized) return;

    if (m_powerState == R15Modem::PowerState::POWERING_ON)
    {
        // Increased settle delay to 3500ms to guarantee the module's core operating 
        // systems have fully stabilized before the GNSS configurations are transmitted.
        if (millis() - m_bootTimer >= 3500) 
        {
            logger.info("LTE Core: Settle window achieved. Forcing state to POWER_ON for GNSS.");
            m_powerState = R15Modem::PowerState::POWER_ON;
            executeBaseConfiguration();
        }
    }
}

bool LTEModemCore::executeBaseConfiguration()
{
    String response;
    sendATCommand("ATE1", response, 200);     // Keep Echo ON so you can see the sent command context
    sendATCommand("AT+CMEE=2", response, 200); // Extended verbose errors
    return true;
}

bool LTEModemCore::verifyModuleCommunication()
{
    String r;
    return sendATCommand("AT", r, 100);
}

bool LTEModemCore::sendATCommand(const String& cmd, String& response, uint32_t timeoutMs)
{
    if (!m_initialized) return false;
    
    while (ModemUART.available()) ModemUART.read(); // Clear channel clutter
    
    Serial.print(F("\n[TX -> SIM7670G]: "));
    Serial.println(cmd);
    
    ModemUART.println(cmd);

    unsigned long start = millis();
    response = "";
    
    while (millis() - start < timeoutMs)
    {
        while (ModemUART.available())
        {
            char c = ModemUART.read();
            response += c;
            Serial.write(c); // Real-time streaming output mirror line
        }
        
        if (response.indexOf("OK\r\n") != -1 || response.indexOf("ERROR\r\n") != -1)
        {
            break;
        }
    }
    return response.indexOf("OK") != -1;
}

void LTEModemCore::shutdown()
{
    if (!m_initialized) return;
    String r;
    sendATCommand("AT+CGNSPWR=0", r, 300); 
    sendATCommand("AT+CPOWD=1", r, 500);   
    m_powerState = R15Modem::PowerState::POWER_OFF;
    logger.info("LTE Core: Powered down completely");
}

bool LTEModemCore::isPoweredOn() const { return m_powerState == R15Modem::PowerState::POWER_ON; }
String LTEModemCore::getIMEI() const { return m_imei; }
R15Modem::PowerState LTEModemCore::getPowerState() const { return m_powerState; }
