#include "dkvstore/common/logger.h"
#include "dkvstore/common/status.h"
#include "common/logger_internal.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unistd.h>
#include <vector>

namespace dkvstore {
namespace {

class StderrCapture {
public:
    StderrCapture() : saved_fd_(::dup(STDERR_FILENO)) {
        char path[] = "/tmp/dkvstore-logger-test-XXXXXX";
        temp_fd_ = ::mkstemp(path);
        if (temp_fd_ >= 0) {
            ::unlink(path);
        }
        if (saved_fd_ >= 0 && temp_fd_ >= 0 &&
            ::dup2(temp_fd_, STDERR_FILENO) >= 0) {
            redirected_ = true;
        }
    }

    StderrCapture(const StderrCapture&) = delete;
    StderrCapture& operator=(const StderrCapture&) = delete;

    ~StderrCapture() {
        Restore();
        if (temp_fd_ >= 0) {
            ::close(temp_fd_);
            temp_fd_ = -1;
        }
    }

    bool valid() const {
        return redirected_;
    }

    std::string stop() {
        Restore();
        std::string output;
        if (temp_fd_ >= 0) {
            if (::lseek(temp_fd_, 0, SEEK_SET) >= 0) {
                char buffer[4096];
                ssize_t count = 0;
                while ((count = ::read(temp_fd_, buffer, sizeof(buffer))) > 0) {
                    output.append(buffer, static_cast<std::size_t>(count));
                }
            }
            ::close(temp_fd_);
            temp_fd_ = -1;
        }
        return output;
    }

private:
    void Restore() {
        if (redirected_) {
            std::fflush(stderr);
            ::dup2(saved_fd_, STDERR_FILENO);
            redirected_ = false;
        }
        if (saved_fd_ >= 0) {
            ::close(saved_fd_);
            saved_fd_ = -1;
        }
    }

    int saved_fd_ = -1;
    int temp_fd_ = -1;
    bool redirected_ = false;
};

std::size_t CountOccurrences(std::string_view text, std::string_view needle) {
    std::size_t count = 0;
    std::size_t position = 0;
    while ((position = text.find(needle, position)) !=
           std::string_view::npos) {
        ++count;
        position += needle.size();
    }
    return count;
}

TEST(LoggerTest, LevelsFormattingAndDynamicMinimum) {
    std::vector<std::string> lines;
    Logger logger(LogLevel::kWarn,
                  [&lines](std::string_view line) {
                      lines.emplace_back(line.data(), line.size());
                  });

    logger.debug("debug");
    logger.info("info");
    logger.warn("warn");
    logger.error("error");

    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0], "[WARN] warn\n");
    EXPECT_EQ(lines[1], "[ERROR] error\n");

    logger.set_min_level(LogLevel::kDebug);
    EXPECT_EQ(logger.min_level(), LogLevel::kDebug);
    logger.debug("debug again");
    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[2], "[DEBUG] debug again\n");
}

TEST(LoggerTest, DefaultSinkWritesCompleteLinesToStderr) {
    StderrCapture capture;
    ASSERT_TRUE(capture.valid());

    Logger logger;
    logger.debug("hidden");
    logger.info("hello");
    logger.warn("warn");
    logger.error("boom");

    const std::string output = capture.stop();
    EXPECT_EQ(output, "[INFO] hello\n[WARN] warn\n[ERROR] boom\n");
}

TEST(LoggerTest, DefaultSinkDoesNotInterleaveAcrossInstances) {
    constexpr int kInstances = 4;
    constexpr int kRecords = 80;
    constexpr std::size_t kPayloadSize = 256;

    StderrCapture capture;
    ASSERT_TRUE(capture.valid());

    std::array<Logger, kInstances> loggers;
    std::vector<std::thread> threads;
    threads.reserve(kInstances);
    for (int i = 0; i < kInstances; ++i) {
        threads.emplace_back([&loggers, i] {
            for (int j = 0; j < kRecords; ++j) {
                std::string message =
                    "worker=" + std::to_string(i) +
                    " seq=" + std::to_string(j) + " payload=" +
                    std::string(kPayloadSize, static_cast<char>('A' + i)) +
                    " END";
                loggers[i].info(message);
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }

    const std::string output = capture.stop();
    std::vector<std::string> lines;
    std::size_t position = 0;
    while (position < output.size()) {
        const std::size_t newline = output.find('\n', position);
        ASSERT_NE(newline, std::string::npos)
            << "partial record at offset " << position;
        lines.emplace_back(output.substr(position, newline - position));
        position = newline + 1;
    }

    ASSERT_EQ(lines.size(),
              static_cast<std::size_t>(kInstances * kRecords));
    for (const std::string& line : lines) {
        EXPECT_EQ(CountOccurrences(line, "[INFO] "), 1u);
        EXPECT_EQ(CountOccurrences(line, "worker="), 1u);
        EXPECT_EQ(CountOccurrences(line, "seq="), 1u);
        EXPECT_EQ(CountOccurrences(line, "payload="), 1u);
        EXPECT_EQ(CountOccurrences(line, "END"), 1u);
        EXPECT_EQ(line.rfind("[INFO] ", 0), 0u);
    }
}

TEST(LoggerTest, CustomSinkCallsAreSerializedForOneInstance) {
    constexpr int kThreads = 4;
    constexpr int kRecords = 20;

    std::atomic<int> active{0};
    std::atomic<int> max_active{0};
    std::atomic<int> calls{0};
    Logger logger(LogLevel::kInfo, [&](std::string_view) {
        calls.fetch_add(1);
        const int current = active.fetch_add(1) + 1;
        int observed = max_active.load();
        while (current > observed &&
               !max_active.compare_exchange_weak(observed, current)) {
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        active.fetch_sub(1);
    });

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&logger] {
            for (int j = 0; j < kRecords; ++j) {
                logger.info("message");
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(calls.load(), kThreads * kRecords);
    EXPECT_EQ(max_active.load(), 1);
}

TEST(LoggerTest, CustomSinkExceptionsAreSwallowed) {
    std::atomic<int> calls{0};
    Logger logger(LogLevel::kInfo, [&calls](std::string_view line) {
        calls.fetch_add(1);
        if (line.find("throw") != std::string_view::npos) {
            throw std::runtime_error("sink failure");
        }
    });

    const Status business_status =
        Status::error(ErrorCode::kNotFound, "business failure");

    EXPECT_NO_THROW(logger.info("throw"));
    EXPECT_NO_THROW(logger.info("after"));
    EXPECT_EQ(calls.load(), 2);
    EXPECT_FALSE(business_status.ok());
    EXPECT_EQ(business_status.code(), ErrorCode::kNotFound);
    EXPECT_EQ(business_status.message(), "business failure");
    EXPECT_NO_THROW(logger.set_min_level(LogLevel::kDebug));
}

TEST(LoggerTest, StderrUnbufferedWriteToFullDeviceFails) {
    std::FILE* stream = std::fopen("/dev/full", "w");
    ASSERT_NE(stream, nullptr);
    ASSERT_EQ(std::setvbuf(stream, nullptr, _IONBF, 0), 0);

    EXPECT_FALSE(detail::write_stream_best_effort(stream, "record\n"));
    EXPECT_NE(std::ferror(stream), 0);

    std::fclose(stream);
}

TEST(LoggerTest, StderrBufferedFlushFailureKeepsErrorFlag) {
    std::FILE* stream = std::fopen("/dev/full", "w");
    ASSERT_NE(stream, nullptr);
    std::array<char, BUFSIZ> buffer{};
    ASSERT_EQ(std::setvbuf(stream, buffer.data(), _IOFBF, buffer.size()), 0);

    EXPECT_FALSE(detail::write_stream_best_effort(stream, "record\n"));
    EXPECT_NE(std::ferror(stream), 0);

    std::fclose(stream);
}

TEST(LoggerTest, CompleteWriteToStderrSinkReturnsSuccess) {
    std::FILE* stream = std::fopen("/dev/null", "w");
    ASSERT_NE(stream, nullptr);
    ASSERT_EQ(std::setvbuf(stream, nullptr, _IONBF, 0), 0);

    EXPECT_TRUE(detail::write_stream_best_effort(stream, "complete\n"));

    std::fclose(stream);
}

TEST(LoggerTest, NonblockingPipeShortWriteIsReported) {
    int fds[2] = {-1, -1};
    ASSERT_EQ(::pipe(fds), 0);

    const int write_flags = ::fcntl(fds[1], F_GETFL, 0);
    ASSERT_GE(write_flags, 0);
    ASSERT_GE(::fcntl(fds[1], F_SETFL, write_flags | O_NONBLOCK), 0);
    const int read_flags = ::fcntl(fds[0], F_GETFL, 0);
    ASSERT_GE(read_flags, 0);
    ASSERT_GE(::fcntl(fds[0], F_SETFL, read_flags | O_NONBLOCK), 0);

    std::array<char, 4096> fill{};
    fill.fill('X');
    std::size_t filled = 0;
    for (;;) {
        const ssize_t count = ::write(fds[1], fill.data(), fill.size());
        if (count > 0) {
            filled += static_cast<std::size_t>(count);
            continue;
        }
        if (count < 0 && errno == EINTR) {
            continue;
        }
        ASSERT_EQ(count, -1);
        ASSERT_TRUE(errno == EAGAIN || errno == EWOULDBLOCK);
        break;
    }
    ASSERT_GE(filled, 4096u);

    std::array<char, 4096> drained{};
    std::size_t drained_count = 0;
    while (drained_count < drained.size()) {
        const ssize_t count =
            ::read(fds[0], drained.data() + drained_count,
                   drained.size() - drained_count);
        ASSERT_GT(count, 0);
        drained_count += static_cast<std::size_t>(count);
    }

    std::FILE* stream = ::fdopen(fds[1], "w");
    ASSERT_NE(stream, nullptr);
    ASSERT_EQ(std::setvbuf(stream, nullptr, _IONBF, 0), 0);

    const std::string line(8192, 'A');
    EXPECT_FALSE(detail::write_stream_best_effort(stream, line));

    std::size_t remaining_filler = filled - drained_count;
    std::array<char, 4096> discard{};
    while (remaining_filler > 0) {
        const ssize_t count =
            ::read(fds[0], discard.data(),
                   std::min(remaining_filler, discard.size()));
        if (count > 0) {
            remaining_filler -= static_cast<std::size_t>(count);
            continue;
        }
        ASSERT_EQ(count, -1);
        ASSERT_TRUE(errno == EAGAIN || errno == EWOULDBLOCK);
        break;
    }
    ASSERT_EQ(remaining_filler, 0u);

    std::string written;
    std::array<char, 256> prefix{};
    for (;;) {
        const ssize_t count = ::read(fds[0], prefix.data(), prefix.size());
        if (count > 0) {
            written.append(prefix.data(), static_cast<std::size_t>(count));
            continue;
        }
        if (count < 0 && errno == EINTR) {
            continue;
        }
        break;
    }

    EXPECT_GT(written.size(), 0u);
    EXPECT_LT(written.size(), line.size());
    EXPECT_EQ(written, line.substr(0, written.size()));

    std::fclose(stream);
    ::close(fds[0]);
}

}  // namespace
}  // namespace dkvstore
