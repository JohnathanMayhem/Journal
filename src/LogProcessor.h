#pragma once
#include <exception>
#include <iostream>
#include <memory>
#include "MPSCQueue.h"
#include <optional>
#include <thread>
#include <chrono>

#include "../lib/Logger.h"
#include "MPSCQueue.h"

enum class LogLevel;

struct LogTask {
    std::string message;
    std::optional<LogLevel> level;
};


class LogProcessor {
public:
    LogProcessor(const std::string& filename, LogLevel default_level, std::size_t queue_size);

    ~LogProcessor();

    void enqueue(std::string msg, std::optional<LogLevel> lvl) const;

private:
    void process_queue();
    void write_task(const LogTask& task); 

    std::unique_ptr<Logger> m_logger;
    std::unique_ptr<MPSCBoundedQueue<LogTask>> m_queue;
    std::atomic<bool> m_stop{false};
    std::thread m_worker;
};

