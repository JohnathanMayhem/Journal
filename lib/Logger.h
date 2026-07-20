#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#if defined(_MSC_VER) // Для Windows
    #ifdef LOGGER_EXPORT
        #define LOGGER_API __declspec(dllexport)
    #else
        #define LOGGER_API __declspec(dllimport)
    #endif
#elif defined(__GNUC__) // Для Linux/macOS
    #ifdef LOGGER_EXPORT
        #define LOGGER_API __attribute__((visibility("default")))
    #else
        #define LOGGER_API
    #endif
#else
    #define LOGGER_API
#endif

enum class LogLevel {
    INFO = 0,
    WARNING = 1,
    ERROR = 2
};

class LOGGER_API Logger {
public:
    Logger(const std::string& filename, LogLevel default_level);
    ~Logger();

    void log(const std::string& message, LogLevel level);

    void set_default_level(LogLevel level);

    LogLevel get_default_level() const;

private:
    std::ofstream m_file;
    LogLevel m_default_level;
    mutable std::mutex m_mutex;

    std::string get_current_time() const;

    static std::string level_to_string(LogLevel level);
};

#endif // LOGGER_H