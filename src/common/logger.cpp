#include "dkvstore/common/logger.h"

#include "logger_internal.h"

#include <cstdio>
#include <mutex>
#include <string>
#include <utility>

namespace dkvstore {
namespace {

const char* level_name(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::kDebug:
            return "DEBUG";
        case LogLevel::kInfo:
            return "INFO";
        case LogLevel::kWarn:
            return "WARN";
        case LogLevel::kError:
            return "ERROR";
    }
    return "UNKNOWN";
}

std::mutex& stderr_mutex() {
    static std::mutex mutex;
    return mutex;
}

}  // namespace

namespace detail {

bool write_stream_best_effort(std::FILE* stream,
                              std::string_view line) noexcept {
    try {
        std::lock_guard<std::mutex> lock(stderr_mutex());
        if (std::fwrite(line.data(), 1, line.size(), stream) != line.size()) {
            return false;
        }
        return std::fflush(stream) == 0;
    } catch (...) {
        return false;
    }
}

}  // namespace detail

Logger::Logger(LogLevel min_level, Sink sink)
    : min_level_(min_level), sink_(std::move(sink)) {}

void Logger::set_min_level(LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);
    min_level_ = level;
}

LogLevel Logger::min_level() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return min_level_;
}

void Logger::log(LogLevel level, std::string_view message) noexcept {
    try {
        std::lock_guard<std::mutex> lock(mutex_);
        if (static_cast<int>(level) < static_cast<int>(min_level_)) {
            return;
        }

        std::string line;
        line += '[';
        line += level_name(level);
        line += "] ";
        if (!message.empty()) {
            line.append(message.data(), message.size());
        }
        line += '\n';

        if (sink_) {
            sink_(line);
        } else {
            detail::write_stream_best_effort(stderr, line);
        }
    } catch (...) {
    }
}

void Logger::debug(std::string_view message) noexcept {
    log(LogLevel::kDebug, message);
}

void Logger::info(std::string_view message) noexcept {
    log(LogLevel::kInfo, message);
}

void Logger::warn(std::string_view message) noexcept {
    log(LogLevel::kWarn, message);
}

void Logger::error(std::string_view message) noexcept {
    log(LogLevel::kError, message);
}

}  // namespace dkvstore
