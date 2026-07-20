#include "../include/Logger.h"
#include <iostream>
#include <string>
#include <thread>
#include <optional>
#include <algorithm>
#include "LogProcessor.h"

std::optional<LogLevel> parse_log_level(std::string str) {
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        return std::toupper(c);
    });
    if (str == "INFO") return LogLevel::INFO;
    if (str == "WARNING") return LogLevel::WARNING;
    if (str == "ERROR") return LogLevel::ERROR;
    return std::nullopt;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Help: " << argv[0] << " <path_to_file> <log_Level (INFO|WARNING|ERROR)>" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    std::optional<LogLevel> default_level = parse_log_level(argv[2]);

    if (!default_level.has_value()) {
        std::cerr << "Error: incorrect default level. Available: INFO, WARNING, ERROR." << std::endl;
        return 1;
    }

    std::unique_ptr<LogProcessor> processor;
    try {
        processor = std::make_unique<LogProcessor>(filename, default_level.value(), 1<<16);
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: initialising Logger: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "Для завершения работы введите команду: exit" << std::endl;

    while (true) {
        std::string message;
        std::cout << "\nLoggerText>>> ";
        if (!std::getline(std::cin, message)) {
            break;
        }

        if (message == "exit") {
            break;
        }

        if (message.empty()) {
            continue;
        }

        std::string level_str;
        std::cout << "LoggerLevel>>> ";
        std::getline(std::cin, level_str);

        std::optional<LogLevel> msg_level;
        if (!level_str.empty()) {
            msg_level = parse_log_level(level_str);
            if (!msg_level.has_value()) {
                std::cout << "Unknown level. Default will be used." << std::endl;
            }
        }

        processor->enqueue(std::move(message), msg_level);
    }

    std::cout << "Waiting porcessing logs..." << std::endl;
    return 0;
}

