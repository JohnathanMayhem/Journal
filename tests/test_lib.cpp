#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <stdexcept>
#include <cstdio>

#include "../lib/Logger.h"

int tests_run = 0;
int tests_passed = 0;

#define ASSERT(condition, message) \
    do { \
        tests_run++; \
        if (!(condition)) { \
            std::cerr << "[FAIL] " << __FUNCTION__ << "(): " << message \
                      << " (Line " << __LINE__ << ")\n"; \
        } else { \
            tests_passed++; \
        } \
    } while (false)

std::vector<std::string> read_file_lines(const std::string& filename) {
    std::vector<std::string> lines;
    std::ifstream file(filename);
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

void cleanup_file(const std::string& filename) {
    std::remove(filename.c_str());
}

void test_initialization_and_getters() {
    const std::string file = "test_init.log";
    cleanup_file(file);
    
    {
        Logger logger(file, LogLevel::WARNING);
        ASSERT(logger.get_default_level() == LogLevel::WARNING, "Default level should be WARNING");
    }
    
    std::ifstream f(file);
    ASSERT(f.is_open(), "Log file should be created on initialization");
    f.close();
    
    cleanup_file(file);
}

void test_log_level_filtering() {
    const std::string file = "test_filter.log";
    cleanup_file(file);
    
    {
        Logger logger(file, LogLevel::WARNING);
        
        logger.log("This is INFO", LogLevel::INFO); 
        logger.log("This is WARNING", LogLevel::WARNING);
        logger.log("This is ERROR", LogLevel::ERROR);
    }
    
    auto lines = read_file_lines(file);
    ASSERT(lines.size() == 2, "Only WARNING and ERROR should be written");
    if (lines.size() >= 2) {
        ASSERT(lines[0].find("[WARNING]") != std::string::npos, "First line should contain [WARNING]");
        ASSERT(lines[1].find("[ERROR]") != std::string::npos, "Second line should contain [ERROR]");
    }
    
    cleanup_file(file);
}

void test_change_default_level() {
    const std::string file = "test_change_level.log";
    cleanup_file(file);
    
    {
        Logger logger(file, LogLevel::ERROR);
        
        logger.log("Hidden warning", LogLevel::WARNING);
        
        logger.set_default_level(LogLevel::INFO);
        ASSERT(logger.get_default_level() == LogLevel::INFO, "Level should be changed to INFO");
        
        logger.log("Visible warning", LogLevel::WARNING);
    }
    
    auto lines = read_file_lines(file);
    ASSERT(lines.size() == 1, "Only one line should be written after level change");
    if (lines.size() >= 1) {
        ASSERT(lines[0].find("Visible warning") != std::string::npos, "The correct message should be written");
    }
    
    cleanup_file(file);
}

void test_log_formatting() {
    const std::string file = "test_format.log";
    cleanup_file(file);
    
    {
        Logger logger(file, LogLevel::INFO);
        logger.log("Test message", LogLevel::INFO);
    }
    
    auto lines = read_file_lines(file);
    ASSERT(lines.size() == 1, "Should write exactly one line");
    
    if (lines.size() == 1) {
        const std::string& line = lines[0];
        ASSERT(line.front() == '[', "Line should start with '['");
        ASSERT(line.find("] [INFO] Test message") != std::string::npos, "Line format is incorrect");
    }
    
    cleanup_file(file);
}

void test_invalid_file_path() {
    bool exception_caught = false;
    try {
        Logger logger("/this_directory_does_not_exist/test.log", LogLevel::INFO);
    } catch (const std::runtime_error& e) {
        exception_caught = true;
    }
    
    ASSERT(exception_caught, "Should throw std::runtime_error when file cannot be opened");
}

void test_thread_safety() {
    const std::string file = "test_threads.log";
    cleanup_file(file);
    
    const int num_threads = 5;
    const int messages_per_thread = 100;
    
    {
        Logger logger(file, LogLevel::INFO);
        
        auto worker = [&logger](int thread_id) {
            for (int i = 0; i < messages_per_thread; ++i) {
                logger.log("Message from thread " + std::to_string(thread_id), LogLevel::INFO);
            }
        };
        
        std::vector<std::thread> threads;
        for (int i = 0; i < num_threads; ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) {
            t.join();
        }
    }
    
    auto lines = read_file_lines(file);
    ASSERT(lines.size() == (num_threads * messages_per_thread), "All messages from all threads should be written");
    
    cleanup_file(file);
}

int main() {
    std::cout << "Starting tests for Logger library...\n" << std::endl;

    test_initialization_and_getters();
    test_log_level_filtering();
    test_change_default_level();
    test_log_formatting();
    test_invalid_file_path();
    test_thread_safety();

    std::cout << "\n========================================\n";
    std::cout << "Tests run:    " << tests_run << "\n";
    std::cout << "Tests passed: " << tests_passed << "\n";
    std::cout << "Tests failed: " << (tests_run - tests_passed) << "\n";
    std::cout << "========================================\n";

    if (tests_run == tests_passed) {
        std::cout << "[SUCCESS] All tests passed!\n";
        return 0;
    } else {
        std::cerr << "[FAILED] Some tests failed.\n";
        return 1;
    }
}