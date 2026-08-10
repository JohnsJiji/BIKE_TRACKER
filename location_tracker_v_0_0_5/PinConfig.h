/*
--------------------------------------------------
R15 Guardian Firmware
Module  : Hardware Pin Configuration Maps
Version : 1.1.2
Board   : Waveshare ESP32-S3 SIM7670G LTE V2
--------------------------------------------------
*/

#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

// Onboard RGB Status Signalling Indicator
#define RGB_PIN           38

// SIM7670G Cellular & GNSS Serial Hardware UART1 Channel Maps
#define MODEM_TX          18
#define MODEM_RX          17
#define MODEM_PWRKEY      21

// High-Performance SD_MMC Storage Channel Pins (1-Bit Mode)
#define SD_CLK            5
#define SD_CMD            4
#define SD_D0             6

#endif // PIN_CONFIG_H
