#pragma once

#include "dkvstore/common/error_code.h"

#include <string>
#include <string_view>

namespace dkvstore {

// A small immutable operation result. It owns its optional error message.
// Concurrent reads of the same const Status are safe.
class [[nodiscard]] Status {
public:
    Status() = delete;

    // Creates a successful status with an empty message.
    static Status success() noexcept;

    // Creates a failed status. ErrorCode::kOk and unlisted ErrorCode values are
    // normalized to kInternalError; the supplied message is retained. The
    // returned status is never ok().
    static Status error(ErrorCode code, std::string_view message = {});

    bool ok() const noexcept;
    explicit operator bool() const noexcept;

    ErrorCode code() const noexcept;
    const std::string& message() const noexcept;
    std::string to_string() const;

private:
    Status(ErrorCode code, std::string message);

    ErrorCode code_;
    std::string message_;
};

}  // namespace dkvstore
