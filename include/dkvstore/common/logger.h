#pragma once

#include <functional>
#include <mutex>
#include <string_view>

namespace dkvstore {

enum class LogLevel {
    kDebug,
    kInfo,
    kWarn,
    kError,
};

class Logger {
public:
    // A custom Sink runs synchronously while the owning Logger's instance
    // mutex is held. It MUST NOT synchronously call any interface of any
    // Logger instance, including log, debug, info, warn, error, set_min_level
    // and min_level, directly or indirectly. Calling the owning instance
    // deadlocks on the non-recursive instance mutex; calling another instance
    // can invert instance-lock acquisition order and deadlock across instances.
    // The Sink must not retain the string_view after the callback returns.
    using Sink = std::function<void(std::string_view line)>;

    // An empty sink selects the default stderr sink. The default output format
    // is "[LEVEL] message\n", with one complete record per write.
    //
    // The default stderr sink is best-effort. It checks both std::fwrite and
    // std::fflush return values. A short write or flush failure drops the
    // current record; bytes already written by a short write cannot be rolled
    // back and may leave a truncated record. It does not retry, does not call
    // std::clearerr, does not write to stdout, and does not propagate
    // exceptions or change the caller's business result or Status.
    //
    // The default stderr sink writes synchronously. std::fwrite and
    // std::fflush may block when stderr is backed by a blocking stream or
    // device; Logger makes no non-blocking-write guarantee. After a write or
    // flush failure, stderr may retain an error indicator. Logger does not
    // call std::clearerr and does not restore the stream state; subsequent
    // logging behavior depends on the underlying FILE stream state and libc
    // behavior.
    explicit Logger(LogLevel min_level = LogLevel::kInfo,
                    Sink sink = {});

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    void set_min_level(LogLevel level);
    LogLevel min_level() const;

    // Logging never propagates exceptions. Formatting, locking, sink and
    // stderr write failures only drop the current record and do not affect
    // other program state, including a caller's Status.
    void log(LogLevel level, std::string_view message) noexcept;
    void debug(std::string_view message) noexcept;
    void info(std::string_view message) noexcept;
    void warn(std::string_view message) noexcept;
    void error(std::string_view message) noexcept;

private:
    mutable std::mutex mutex_;
    LogLevel min_level_;
    Sink sink_;
};

}  // namespace dkvstore
