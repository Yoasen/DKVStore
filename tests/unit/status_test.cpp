#include "dkvstore/common/status.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

static_assert(!std::is_default_constructible<dkvstore::Status>::value,
              "Status must not be publicly default constructible");
static_assert(std::is_same<
                  std::underlying_type<dkvstore::ErrorCode>::type,
                  std::uint16_t>::value,
              "ErrorCode must use std::uint16_t");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kOk) == 0u,
              "kOk must be 0");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kInvalidArgument) == 1u,
              "kInvalidArgument must be 1");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kInvalidProtocol) == 2u,
              "kInvalidProtocol must be 2");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kNotFound) == 3u,
              "kNotFound must be 3");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kKeyTooLarge) == 4u,
              "kKeyTooLarge must be 4");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kValueTooLarge) == 5u,
              "kValueTooLarge must be 5");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kRequestTooLarge) == 6u,
              "kRequestTooLarge must be 6");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kIoError) == 7u,
              "kIoError must be 7");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kStorageError) == 8u,
              "kStorageError must be 8");
static_assert(static_cast<std::uint16_t>(dkvstore::ErrorCode::kInternalError) == 9u,
              "kInternalError must be 9");

namespace dkvstore {
namespace {

TEST(ErrorCodeTest, NamesAreStable) {
    EXPECT_EQ(error_code_to_string(ErrorCode::kOk), std::string_view("OK"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kInvalidArgument),
              std::string_view("INVALID_ARGUMENT"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kInvalidProtocol),
              std::string_view("INVALID_PROTOCOL"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kNotFound),
              std::string_view("NOT_FOUND"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kKeyTooLarge),
              std::string_view("KEY_TOO_LARGE"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kValueTooLarge),
              std::string_view("VALUE_TOO_LARGE"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kRequestTooLarge),
              std::string_view("REQUEST_TOO_LARGE"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kIoError),
              std::string_view("IO_ERROR"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kStorageError),
              std::string_view("STORAGE_ERROR"));
    EXPECT_EQ(error_code_to_string(ErrorCode::kInternalError),
              std::string_view("INTERNAL_ERROR"));
}

TEST(ErrorCodeTest, UnknownValueMapsToUnknown) {
    const auto unknown = static_cast<ErrorCode>(std::uint16_t{0xFFFF});
    EXPECT_EQ(error_code_to_string(unknown), std::string_view("UNKNOWN"));
}

TEST(StatusTest, SuccessIsOkWithEmptyMessage) {
    const Status status = Status::success();
    EXPECT_TRUE(status.ok());
    EXPECT_TRUE(static_cast<bool>(status));
    EXPECT_EQ(status.code(), ErrorCode::kOk);
    EXPECT_TRUE(status.message().empty());
    EXPECT_EQ(status.to_string(), "OK");
}

TEST(StatusTest, ErrorCarriesCodeAndOwnedMessage) {
    std::string source = "key is missing";
    const Status status = Status::error(ErrorCode::kNotFound, source);
    source = "changed";

    EXPECT_FALSE(status.ok());
    EXPECT_FALSE(static_cast<bool>(status));
    EXPECT_EQ(status.code(), ErrorCode::kNotFound);
    EXPECT_EQ(status.message(), "key is missing");
    EXPECT_EQ(status.to_string(), "NOT_FOUND: key is missing");
}

TEST(StatusTest, ErrorWithoutMessageFormatsAsCodeOnly) {
    const Status status = Status::error(ErrorCode::kKeyTooLarge);
    EXPECT_FALSE(status.ok());
    EXPECT_EQ(status.to_string(), "KEY_TOO_LARGE");
}

TEST(StatusTest, ErrorWithOkCodeIsNormalized) {
    const Status status = Status::error(ErrorCode::kOk, "context");
    EXPECT_FALSE(status.ok());
    EXPECT_EQ(status.code(), ErrorCode::kInternalError);
    EXPECT_EQ(status.message(), "context");
    EXPECT_EQ(status.to_string(), "INTERNAL_ERROR: context");
}

TEST(StatusTest, ErrorWithOkCodeAndEmptyMessageIsStillFailure) {
    const Status status = Status::error(ErrorCode::kOk);
    EXPECT_FALSE(status.ok());
    EXPECT_EQ(status.code(), ErrorCode::kInternalError);
    EXPECT_TRUE(status.message().empty());
}

TEST(StatusTest, NonOkErrorCodesAlwaysProduceFailure) {
    for (std::uint16_t value = 1; value <= 9; ++value) {
        const auto code = static_cast<ErrorCode>(value);
        const Status status = Status::error(code, "detail");
        EXPECT_FALSE(status.ok());
        EXPECT_EQ(status.code(), code);
        EXPECT_EQ(status.message(), "detail");
    }
}

TEST(StatusTest, UnknownErrorCodesAreNormalizedToInternalError) {
    const std::uint16_t values[] = {10, 0xFFFF};
    for (const std::uint16_t value : values) {
        const Status status =
            Status::error(static_cast<ErrorCode>(value), "context");
        EXPECT_FALSE(status.ok());
        EXPECT_EQ(status.code(), ErrorCode::kInternalError);
        EXPECT_EQ(status.message(), "context");
        EXPECT_EQ(status.to_string(), "INTERNAL_ERROR: context");
    }

    const Status no_message =
        Status::error(static_cast<ErrorCode>(std::uint16_t{10}));
    EXPECT_FALSE(no_message.ok());
    EXPECT_EQ(no_message.code(), ErrorCode::kInternalError);
    EXPECT_TRUE(no_message.message().empty());
}

}  // namespace
}  // namespace dkvstore
