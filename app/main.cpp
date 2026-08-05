#include <atomic>
#include <cctype>
#include <iostream>
#include <string>
#include <thread>
#include <utility>

#include "logger/logger.h"
#include "logger/thread_safe_queue.h"

namespace {

bool iequals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

bool parse_level(const std::string& s, LogLevel& out) {
    if (iequals(s, "DEBUG")) {
        out = LOG_LEVEL_DEBUG;
        return true;
    }
    if (iequals(s, "INFO")) {
        out = LOG_LEVEL_INFO;
        return true;
    }
    if (iequals(s, "ERROR")) {
        out = LOG_LEVEL_ERROR;
        return true;
    }
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "usage: logger_app <logfile> [default_level]\n"
                     "default_level: DEBUG | INFO | ERROR (default: INFO)\n";
        return 1;
    }

    LogLevel default_level = LOG_LEVEL_INFO;
    if (argc == 3 && !parse_level(argv[2], default_level)) {
        std::cerr << "invalid level: " << argv[2] << "\n";
        return 1;
    }

    Logger logger;
    if (logger.init(argv[1], default_level) != 0) {
        std::cerr << "failed to open log file: " << argv[1] << "\n";
        return 1;
    }

    ThreadSafeQueue<std::pair<LogLevel, std::string>> queue;
    std::atomic<int> written{0};
    std::atomic<int> pushed{0};
    std::atomic<int> processed{0};

    std::thread worker([&]() {
        std::pair<LogLevel, std::string> item;
        while (queue.wait_pop(item)) {
            if (logger.log(item.first, item.second) == 0) {
                ++written;
            }
            ++processed;
        }
    });

    std::string line;
    while (std::getline(std::cin, line)) {
        const size_t begin = line.find_first_not_of(" \t");
        if (begin == std::string::npos) {
            continue;
        }
        const std::string trimmed = line.substr(begin);
        const size_t end = trimmed.find_first_of(" \t");
        const std::string token = trimmed.substr(0, end);

        if (iequals(token, "exit") || iequals(token, "quit")) {
            break;
        }

        if (iequals(token, "LEVEL")) {
            const size_t arg_begin = trimmed.find_first_not_of(" \t", end);
            LogLevel new_level;
            if (end == std::string::npos || arg_begin == std::string::npos ||
                !parse_level(trimmed.substr(arg_begin), new_level)) {
                std::cout << "usage: LEVEL DEBUG|INFO|ERROR\n";
                continue;
            }
            {
                const int target = pushed.load();
                while (processed.load() < target) {
                    std::this_thread::yield();
                }
            }
            logger.set_level(new_level);
            default_level = new_level;
            std::cout << "level set\n";
            continue;
        }

        std::string message = trimmed;
        LogLevel level = default_level;
        if (end != std::string::npos) {
            LogLevel parsed;
            const size_t rest_begin = trimmed.find_first_not_of(" \t", end);
            if (parse_level(token, parsed) && rest_begin != std::string::npos) {
                level = parsed;
                message = trimmed.substr(rest_begin);
            }
        }

        if (message.empty()) {
            std::cout << "empty message, try again\n";
            continue;
        }

        queue.push(std::make_pair(level, message));
        ++pushed;
    }

    queue.close();
    worker.join();
    logger.shutdown();

    std::cout << "done, written=" << written.load() << "\n";
    if (logger.write_failed()) {
        std::cerr << "error: some log entries could not be written to disk\n";
        return 2;
    }
    return 0;
}
