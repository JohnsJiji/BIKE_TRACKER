/*
--------------------------------------------------
R15 Guardian Firmware
Module : Logger
Version: 0.3.0
--------------------------------------------------
*/

#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>

enum class LogLevel : uint8_t
{
    DEBUG = 0,
    INFO,
    WARN,
    ERROR,
    NONE
};

class Logger
{
public:
    //==================================================
    // Production Data Layout Definition
    //==================================================
    struct LogEvent 
    {
        uint32_t timestamp;
        LogLevel level;
        char message[128]; // Matches LOGGER_MAX_MESSAGE_LENGTH limit
    };

    Logger();

    bool begin();
    void update();

    void debug(const String &message);
    void info(const String &message);
    void warn(const String &message);
    void error(const String &message);

    void setLevel(LogLevel level);
    LogLevel getLevel() const;

    bool isReady() const;

    void setTimestamp(const String &timestamp);

    //==================================================
    // RAM Transaction Access Endpoints
    //==================================================
    uint16_t getBufferedCount() const;
    bool getBufferedEvent(uint16_t index, LogEvent &event) const;
    String levelToString(LogLevel level);

private:
    void write(LogLevel level, const String &message);
    String buildTimestamp();

private:
    bool m_ready;
    LogLevel m_level;
    String m_timestamp;

    //==================================================
    // Circular Ring Buffer Allocations (No Heap Fragmentation)
    //==================================================
    static constexpr uint16_t BUFFER_SIZE = 50; 
    LogEvent m_buffer[BUFFER_SIZE];
    uint16_t m_head;
    uint16_t m_count;
};

extern Logger logger;

#endif // LOGGER_H
