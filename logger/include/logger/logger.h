#pragma once 

#include <atomic>
#include <fstream>
#include <string>
#include <thread>

#include "logger/thread_safe_queue.h"

typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO = 1,
    LOG_LEVEL_ERROR = 2
} LogLevel;

struct LogRecord {
    LogLevel level;
    std::string message;
    std::string timestamp;
};

class Logger {

private:
    ThreadSafeQueue<LogRecord> queue_;
    std::atomic<LogLevel> level_{LOG_LEVEL_INFO};
    std::atomic<bool> initialized_{false};
    std::atomic<bool> write_failed_{false};
    std::thread writer_;
    std::ofstream file_;

    void writer_loop();
public:

    Logger() = default;
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    int init(const std::string& filename, LogLevel default_level);
    int log(LogLevel level, const std::string& message);
    void set_level(LogLevel level);
    LogLevel get_level() const;
    bool write_failed() const;
    void shutdown();
};