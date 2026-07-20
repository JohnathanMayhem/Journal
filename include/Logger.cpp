#define LOGGER_EXPORT
#include "Logger.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

Logger::Logger(const std::string& filename, LogLevel default_level)
    : m_default_level(default_level)
{
    m_file.open(filename, std::ios::out | std::ios::app);
    if (!m_file.is_open()) {
        throw std::runtime_error("Can't open or create file: " + filename);
    }
}

Logger::~Logger() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_file.is_open()) {
        m_file.close();
    }
}

void Logger::log(const std::string& message, LogLevel level) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (level < m_default_level) {
        return;
    }

    if (!m_file.good()) {
        throw std::runtime_error("Failed processing filestream.");
    }

    m_file << "[" << get_current_time() << "] "
           << "[" << level_to_string(level) << "] "
           << message << std::endl;

    if (m_file.fail()) {
        throw std::runtime_error("Can't write to filestream.");
    }
}

void Logger::set_default_level(LogLevel level) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_default_level = level;
}

LogLevel Logger::get_default_level() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_default_level;
}

std::string Logger::get_current_time() const {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::tm tm_now;

#if defined(_MSC_VER)
    localtime_s(&tm_now, &time_t_now);
#else
    localtime_r(&time_t_now, &tm_now);
#endif

    std::ostringstream oss;
    oss << std::put_time(&tm_now, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string Logger::level_to_string(LogLevel level) {
    switch (level) {
        case LogLevel::INFO:    return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR:   return "ERROR";
        default:                return "UNKNOWN";
    }
}