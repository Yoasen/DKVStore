#include "dkvstore/common/config.h"

#include <gtest/gtest.h>

#include <atomic>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace dkvstore {
namespace {

TEST(ConfigTest, DefineAndGetDefaultValue) {
    Config config;
    int validator_calls = 0;
    const Status defined = config.define(
        "mode", "read",
        [&validator_calls](std::string_view value) {
            ++validator_calls;
            EXPECT_EQ(value, std::string_view("read"));
            return Status::success();
        });

    ASSERT_TRUE(defined.ok());
    EXPECT_EQ(validator_calls, 1);

    std::string value = "old";
    const Status got = config.get("mode", value);
    ASSERT_TRUE(got.ok());
    EXPECT_EQ(value, "read");
    EXPECT_EQ(validator_calls, 1);
}

TEST(ConfigTest, EmptyKeyIsRejectedWithoutCallingValidator) {
    Config config;
    int validator_calls = 0;
    const Status defined = config.define(
        "", "value", [&validator_calls](std::string_view) {
            ++validator_calls;
            return Status::success();
        });
    EXPECT_FALSE(defined.ok());
    EXPECT_EQ(defined.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(validator_calls, 0);

    std::string output = "keep";
    const Status got = config.get("", output);
    EXPECT_FALSE(got.ok());
    EXPECT_EQ(got.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(output, "keep");

    const Status set = config.set("", "value");
    EXPECT_FALSE(set.ok());
    EXPECT_EQ(set.code(), ErrorCode::kInvalidArgument);
}

TEST(ConfigTest, InvalidDefaultDoesNotRegisterKey) {
    Config config;
    int validator_calls = 0;
    const Status defined = config.define(
        "limit", "bad",
        [&validator_calls](std::string_view value) {
            ++validator_calls;
            EXPECT_EQ(value, std::string_view("bad"));
            return Status::error(ErrorCode::kInvalidProtocol,
                                 "invalid default");
        });
    EXPECT_FALSE(defined.ok());
    EXPECT_EQ(defined.code(), ErrorCode::kInvalidProtocol);
    EXPECT_EQ(defined.message(), "invalid default");
    EXPECT_EQ(validator_calls, 1);

    std::string output = "keep";
    const Status got = config.get("limit", output);
    EXPECT_FALSE(got.ok());
    EXPECT_EQ(got.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(output, "keep");
}

TEST(ConfigTest, DuplicateDefinitionDoesNotCallValidator) {
    Config config;
    ASSERT_TRUE(config.define("limit", "one").ok());

    int validator_calls = 0;
    const Status duplicate = config.define(
        "limit", "two", [&validator_calls](std::string_view) {
            ++validator_calls;
            return Status::success();
        });
    EXPECT_FALSE(duplicate.ok());
    EXPECT_EQ(duplicate.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(validator_calls, 0);

    std::string output;
    ASSERT_TRUE(config.get("limit", output).ok());
    EXPECT_EQ(output, "one");
}

TEST(ConfigTest, SetValidatesAndValidatorRunsForSameValue) {
    Config config;
    int validator_calls = 0;
    const auto validator = [&validator_calls](std::string_view value) {
        ++validator_calls;
        if (value == "bad") {
            return Status::error(ErrorCode::kInvalidArgument, "bad value");
        }
        return Status::success();
    };

    ASSERT_TRUE(config.define("limit", "one", validator).ok());
    EXPECT_EQ(validator_calls, 1);

    ASSERT_TRUE(config.set("limit", "two").ok());
    EXPECT_EQ(validator_calls, 2);

    ASSERT_TRUE(config.set("limit", "two").ok());
    EXPECT_EQ(validator_calls, 3);

    const Status failed = config.set("limit", "bad");
    EXPECT_FALSE(failed.ok());
    EXPECT_EQ(failed.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(failed.message(), "bad value");
    EXPECT_EQ(validator_calls, 4);

    std::string output = "old";
    ASSERT_TRUE(config.get("limit", output).ok());
    EXPECT_EQ(output, "two");
    EXPECT_EQ(validator_calls, 4);
}

TEST(ConfigTest, UndefinedKeyDoesNotCallValidator) {
    Config config;
    int validator_calls = 0;
    ASSERT_TRUE(config
                    .define("limit", "one",
                            [&validator_calls](std::string_view) {
                                ++validator_calls;
                                return Status::success();
                            })
                    .ok());
    EXPECT_EQ(validator_calls, 1);

    const Status set = config.set("missing", "value");
    EXPECT_FALSE(set.ok());
    EXPECT_EQ(set.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(validator_calls, 1);

    std::string output = "keep";
    const Status got = config.get("missing", output);
    EXPECT_FALSE(got.ok());
    EXPECT_EQ(got.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(output, "keep");
    EXPECT_EQ(validator_calls, 1);
}

TEST(ConfigTest, GetMissingLeavesOutputUnchanged) {
    Config config;
    ASSERT_TRUE(config.define("limit", "one").ok());

    std::string output = "keep";
    const Status got = config.get("missing", output);
    EXPECT_FALSE(got.ok());
    EXPECT_EQ(got.code(), ErrorCode::kInvalidArgument);
    EXPECT_EQ(output, "keep");
}

TEST(ConfigTest, DefineValidatorExceptionLeavesNoRegistration) {
    Config config;
    EXPECT_THROW(
        static_cast<void>(config.define(
            "limit", "one",
            [](std::string_view) -> Status {
                throw std::runtime_error("define boom");
            })),
        std::runtime_error);

    std::string output = "keep";
    const Status got = config.get("limit", output);
    EXPECT_FALSE(got.ok());
    EXPECT_EQ(output, "keep");
}

TEST(ConfigTest, SetValidatorExceptionLeavesOldValue) {
    Config config;
    int validator_calls = 0;
    ASSERT_TRUE(config
                    .define("limit", "one",
                            [&validator_calls](std::string_view value) {
                                ++validator_calls;
                                if (value == "throw") {
                                    throw std::runtime_error("set boom");
                                }
                                return Status::success();
                            })
                    .ok());
    EXPECT_EQ(validator_calls, 1);

    std::string output = "old";
    EXPECT_THROW(static_cast<void>(config.set("limit", "throw")),
                 std::runtime_error);
    ASSERT_TRUE(config.get("limit", output).ok());
    EXPECT_EQ(output, "one");
    EXPECT_EQ(validator_calls, 2);
}

TEST(ConfigTest, EmptyValueIsAllowedWhenNoValidatorRejectsIt) {
    Config config;
    ASSERT_TRUE(config.define("empty", "").ok());

    std::string output = "old";
    ASSERT_TRUE(config.get("empty", output).ok());
    EXPECT_TRUE(output.empty());
}

TEST(ConfigTest, ByValueValidatorStateIsStoredAndSetDoesNotPersistIt) {
    Config config;
    auto validator = [calls = 0](std::string_view value) mutable {
        ++calls;
        if (value == "reject") {
            return Status::error(ErrorCode::kInvalidArgument,
                                 "calls=" + std::to_string(calls));
        }
        return Status::success();
    };

    ASSERT_TRUE(config.define("mode", "one", validator).ok());

    const Status first_failure = config.set("mode", "reject");
    ASSERT_FALSE(first_failure.ok());
    EXPECT_EQ(first_failure.message(), "calls=2");

    const Status second_failure = config.set("mode", "reject");
    ASSERT_FALSE(second_failure.ok());
    EXPECT_EQ(second_failure.message(), "calls=2");
}

TEST(ConfigTest, CopyCopiesValuesAndValidatorState) {
    Config config;
    auto validator = [calls = 0](std::string_view value) mutable {
        ++calls;
        if (value == "reject") {
            return Status::error(ErrorCode::kInvalidArgument,
                                 "calls=" + std::to_string(calls));
        }
        return Status::success();
    };
    ASSERT_TRUE(config.define("mode", "one", validator).ok());

    Config copy(config);

    ASSERT_TRUE(config.set("mode", "two").ok());
    ASSERT_TRUE(copy.set("mode", "three").ok());

    std::string original_value;
    std::string copy_value;
    ASSERT_TRUE(config.get("mode", original_value).ok());
    ASSERT_TRUE(copy.get("mode", copy_value).ok());
    EXPECT_EQ(original_value, "two");
    EXPECT_EQ(copy_value, "three");

    const Status original_failure = config.set("mode", "reject");
    ASSERT_FALSE(original_failure.ok());
    EXPECT_EQ(original_failure.message(), "calls=2");

    const Status copy_failure = copy.set("mode", "reject");
    ASSERT_FALSE(copy_failure.ok());
    EXPECT_EQ(copy_failure.message(), "calls=2");
}

TEST(ConfigTest, ConcurrentGetOnConstConfigIsSafe) {
    Config config;
    ASSERT_TRUE(config.define("limit", "42").ok());
    const Config& shared = config;

    constexpr int kThreads = 8;
    constexpr int kIterations = 1000;
    std::atomic<int> failures{0};
    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&shared, &failures] {
            for (int j = 0; j < kIterations; ++j) {
                std::string value;
                const Status got = shared.get("limit", value);
                if (!got.ok() || value != "42") {
                    failures.fetch_add(1);
                }
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(failures.load(), 0);
}

}  // namespace
}  // namespace dkvstore
