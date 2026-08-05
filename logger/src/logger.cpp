#include "logger/logger.h"

#include <chrono>
#include <cstdio>
#include <ctime>

namespace {

const char* level_name(LogLevel level) {
    switch (level) {
        case LOG_LEVEL_DEBUG:
            return "DEBUG";
        case LOG_LEVEL_INFO:
            return "INFO";
        case LOG_LEVEL_ERROR:
            return "ERROR";
    }
    return "UNKNOWN";
}

std::string timestamp_now() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm local_tm;
    localtime_r(&t, &local_tm);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &local_tm);
    return buf;
}

}  

Logger::~Logger() {
    shutdown();
}

int Logger::init(const std::string& filename, LogLevel default_level) {
    if (initialized_.load()) {
        return -2;
    }
    file_.open(filename, std::ios::out | std::ios::app);
    if (!file_.is_open()) {
        return -1;
    }
    level_.store(default_level);
    initialized_.store(true);
    try {
        writer_ = std::thread(&Logger::writer_loop, this);
    } catch (...) {
        initialized_.store(false);
        file_.close();
        throw;
    }
    return 0;
}

int Logger::log(LogLevel level, const std::string& message) {
    if (!initialized_.load()) {
        return -1;
    }
    if (level < level_.load()) {
        return 1;
    }
    queue_.push(LogRecord{level, message, timestamp_now()});
    return 0;
}

void Logger::set_level(LogLevel level) {
    level_.store(level);
}

LogLevel Logger::get_level() const {
    return level_.load();
}

bool Logger::write_failed() const {
    return write_failed_.load();
}

void Logger::shutdown() {
    if (!initialized_.exchange(false)) {
        return;
    }
    queue_.close();
    if (writer_.joinable()) {
        writer_.join();
    }
    file_.close();
}

void Logger::writer_loop() {
    LogRecord rec;
    while (queue_.wait_pop(rec)) {
        file_ << "[" << rec.timestamp << "] [" << level_name(rec.level) << "] "
              << rec.message << "\n";
        file_.flush();
        if (file_.fail()) {
            write_failed_.store(true);
        }
    }
}
