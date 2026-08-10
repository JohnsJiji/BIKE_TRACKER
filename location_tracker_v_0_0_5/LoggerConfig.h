/*
--------------------------------------------------
R15 Guardian Firmware
Module : Logger Configuration
Version: 0.2.1
Board  : Waveshare ESP32-S3 SIM7670G
License: MIT
--------------------------------------------------
*/

#ifndef LOGGER_CONFIG_H
#define LOGGER_CONFIG_H

#include <Arduino.h>
#include "Logger.h" // Centralized LogLevel definition

//--------------------------------------------------
// Logger Enable
//--------------------------------------------------
#define LOGGER_ENABLE               1

//--------------------------------------------------
// Serial Output
//--------------------------------------------------
#define LOGGER_SERIAL_ENABLE        1

//--------------------------------------------------
// SD Card Logging
//--------------------------------------------------
#define LOGGER_SD_ENABLE            1

//--------------------------------------------------
// Ring Buffer
//--------------------------------------------------
#define LOGGER_BUFFER_ENABLE        1

// Number of messages stored in RAM
#define LOGGER_BUFFER_SIZE          500

// Maximum length of one log line
#define LOGGER_MAX_MESSAGE_LENGTH   128

//--------------------------------------------------
// Log File Names
//--------------------------------------------------
#define LOGGER_BOOT_FILE    "/logs/debug/boot.log"
#define LOGGER_SYSTEM_FILE  "/logs/debug/system.log"
#define LOGGER_ERROR_FILE   "/logs/debug/error.log"

//--------------------------------------------------
// Time
//--------------------------------------------------
#define LOGGER_USE_RTC      0
#define LOGGER_USE_GNSS     1

#endif // LOGGER_CONFIG_H
