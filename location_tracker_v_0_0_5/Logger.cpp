/*
--------------------------------------------------
R15 Guardian Firmware
Module : Logger
Version : 0.3.0
--------------------------------------------------
*/

#include "Logger.h"

Logger logger;

Logger::Logger()
{
    m_ready = false;
    m_level = LogLevel::INFO;
    m_timestamp = "";
    m_head = 0;
    m_count = 0;
}

bool Logger::begin()
{
    Serial.println();
    Serial.println("==============================");
    Serial.println("Logger Started");
    Serial.println("==============================");

    m_ready = true;
    return true;
}

void Logger::update()
{
    // Future use
}

void Logger::debug(const String &message)
{
    if (m_level <= LogLevel::DEBUG)
        write(LogLevel::DEBUG, message);
}

void Logger::info(const String &message)
{
    if (m_level <= LogLevel::INFO)
        write(LogLevel::INFO, message);
}

void Logger::warn(const String &message)
{
    if (m_level <= LogLevel::WARN)
        write(LogLevel::WARN, message);
}

void Logger::error(const String &message)
{
    if (m_level <= LogLevel::ERROR)
        write(LogLevel::ERROR, message);
}

//==================================================
// Core Logging Processor & Ring Inserter
//==================================================
void Logger::write(LogLevel level, const String &message)
{
    // 1. Maintain Standard Serial Console Output
    Serial.print("[");
    Serial.print(buildTimestamp());
    Serial.print("] ");
    Serial.print(levelToString(level));
    Serial.print(" ");
    Serial.println(message);

    // 2. Safely Intercept event to populate Circular Ring Matrix
    LogEvent &newEvent = m_buffer[m_head];
    newEvent.timestamp = millis();
    newEvent.level = level;
    
    // Fast raw array boundary copy protection
    size_t copyLength = message.length();
    if (copyLength > 127) copyLength = 127;
    memcpy(newEvent.message, message.c_str(), copyLength);
    newEvent.message[copyLength] = '\0';

    // Step circular pointers ahead
    m_head = (m_head + 1) % BUFFER_SIZE;
    if (m_count < BUFFER_SIZE) 
    {
        m_count++;
    }
}

String Logger::levelToString(LogLevel level)
{
    switch (level)
    {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        default:              return "NONE ";
    }
}

String Logger::buildTimestamp()
{
    if (m_timestamp.length() > 0)
        return m_timestamp;

    return String(millis());
}

void Logger::setLevel(LogLevel level)
{
    m_level = level;
}

LogLevel Logger::getLevel() const
{
    return m_level;
}

bool Logger::isReady() const
{
    return m_ready;
}

void Logger::setTimestamp(const String &timestamp)
{
    m_timestamp = timestamp;
}

//==================================================
// RAM Dynamic Fetch Logic
//==================================================
uint16_t Logger::getBufferedCount() const 
{
    return m_count;
}

bool Logger::getBufferedEvent(uint16_t index, LogEvent &event) const 
{
    if (index >= m_count) return false;

    // Step backward from current active transaction logs
    int16_t targetIdx = (int16_t)m_head - 1 - (int16_t)index;
    if (targetIdx < 0) 
    {
        targetIdx += BUFFER_SIZE;
    }

    event = m_buffer[targetIdx];
    return true;
}
