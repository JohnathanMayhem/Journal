#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <cstdio>

#include "../src/LogProcessor.h" 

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

void test_basic_enqueue_and_process() {
    const std::string file = "test_proc_basic.log";
    cleanup_file(file);
    {
        LogProcessor processor(file, LogLevel::INFO, 10);
        processor.enqueue("Test message 1", LogLevel::INFO);
        processor.enqueue("Test message 2", LogLevel::WARNING);
    } 
    
    auto lines = read_file_lines(file);
    ASSERT(lines.size() == 2, "Should write exactly 2 lines");
    if (lines.size() == 2) {
        ASSERT(lines[0].find("[INFO]") != std::string::npos, "First line should be INFO");
        ASSERT(lines[1].find("[WARNING]") != std::string::npos, "Second line should be WARNING");
    }
    
    cleanup_file(file);
}

void test_optional_log_level() {
    const std::string file = "test_proc_optional.log";
    cleanup_file(file);
    
    {
        LogProcessor processor(file, LogLevel::ERROR, 10);
        
        processor.enqueue("Message with default level", std::nullopt);
        
        processor.enqueue("Ignored message", LogLevel::INFO);
    }
    
    auto lines = read_file_lines(file);
    ASSERT(lines.size() == 1, "Only ERROR level message should be recorded");
    if (!lines.empty()) {
        ASSERT(lines[0].find("[ERROR]") != std::string::npos, "Message should be logged as ERROR");
        ASSERT(lines[0].find("Message with default level") != std::string::npos, "Correct text should be logged");
    }
    
    cleanup_file(file);
}

void test_multithreaded_producers() {
    const std::string file = "test_proc_mpsc.log";
    cleanup_file(file);
    
    const int num_threads = 4;
    const int messages_per_thread = 50;
    
    {
        LogProcessor processor(file, LogLevel::INFO, 256);
        
        auto worker = [&processor](int thread_id) {
            for (int i = 0; i < messages_per_thread; ++i) {
                processor.enqueue("Msg from thread " + std::to_string(thread_id), LogLevel::INFO);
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
    ASSERT(lines.size() == (num_threads * messages_per_thread), "All messages from all threads must be written");
    
    cleanup_file(file);
}


int main() {
    std::cout << "Starting tests for LogProcessor...\n" << std::endl;

    test_basic_enqueue_and_process();
    test_optional_log_level();
    test_multithreaded_producers();

    std::cout << "\n========================================\n";
    std::cout << "Tests run:    " << tests_run << "\n";
    std::cout << "Tests passed: " << tests_passed << "\n";
    std::cout << "Tests failed: " << (tests_run - tests_passed) << "\n";
    std::cout << "========================================\n";

    if (tests_run == tests_passed) {
        std::cout << "[SUCCESS] All LogProcessor tests passed!\n";
        return 0;
    } else {
        std::cerr << "[FAILED] Some LogProcessor tests failed.\n";
        return 1;
    }
}