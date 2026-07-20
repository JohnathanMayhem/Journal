#include "LogProcessor.h"

LogProcessor::LogProcessor(const std::string& filename, LogLevel default_level, std::size_t queue_size) {
    m_queue = std::make_unique<MPSCBoundedQueue<LogTask>>(queue_size);
    m_logger = std::make_unique<Logger>(filename, default_level);
    m_worker = std::thread(&LogProcessor::process_queue, this);
}

LogProcessor::~LogProcessor() {
    m_stop.store(true, std::memory_order_release);

    if (m_worker.joinable()) {
        m_worker.join();
    }
}

void LogProcessor::enqueue(std::string msg, std::optional<LogLevel> lvl) const {
    m_queue->Enqueue(LogTask{std::move(msg), lvl});
}

void LogProcessor::write_task(const LogTask& task) {
    try {
        LogLevel level_to_log = task.level.value_or(m_logger->get_default_level());
        m_logger->log(task.message, level_to_log);
    } catch (const std::exception& e) {
        std::cerr << "\n[Error in writing loop]: " << e.what() << std::endl;
    }
}

void LogProcessor::process_queue() {
    LogTask task;
    
    while (!m_stop.load(std::memory_order_acquire)) {
        if (m_queue->Dequeue(task)) {
            write_task(task);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    while (m_queue->Dequeue(task)) {
        write_task(task);
    }
}