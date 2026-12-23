#pragma once

#include <cstdint>
#include <string_view>

namespace dkvstore {

// Stable internal error codes required by the PRD. These values are not a
// protocol wire format; later protocol code must map them explicitly.
enum class ErrorCode : std::uint16_t {
    kOk = 0,
    kInvalidArgument = 1,
    kInvalidProtocol = 2,
    kNotFound = 3,
    kKeyTooLarge = 4,
    kValueTooLarge = 5,
    kRequestTooLarge = 6,
    kIoError = 7,
    kStorageError = 8,
    kInternalError = 9,
};

static_assert(static_cast<std::uint16_t>(ErrorCode::kOk) == 0);
static_assert(static_cast<std::uint16_t>(ErrorCode::kInvalidArgument) == 1);
static_assert(static_cast<std::uint16_t>(ErrorCode::kInvalidProtocol) == 2);
static_assert(static_cast<std::uint16_t>(ErrorCode::kNotFound) == 3);
static_assert(static_cast<std::uint16_t>(ErrorCode::kKeyTooLarge) == 4);
static_assert(static_cast<std::uint16_t>(ErrorCode::kValueTooLarge) == 5);
static_assert(static_cast<std::uint16_t>(ErrorCode::kRequestTooLarge) == 6);
static_assert(static_cast<std::uint16_t>(ErrorCode::kIoError) == 7);
static_assert(static_cast<std::uint16_t>(ErrorCode::kStorageError) == 8);
static_assert(static_cast<std::uint16_t>(ErrorCode::kInternalError) == 9);

// Returns the uppercase name of the code, or "UNKNOWN" for an unlisted value.
[[nodiscard]] std::string_view error_code_to_string(ErrorCode code) noexcept;

}  // namespace dkvstore
