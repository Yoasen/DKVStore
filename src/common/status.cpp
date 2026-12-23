#include "dkvstore/common/status.h"

#include <utility>

namespace dkvstore {
namespace {

bool is_known_error_code(ErrorCode code) noexcept {
    switch (code) {
        case ErrorCode::kOk:
        case ErrorCode::kInvalidArgument:
        case ErrorCode::kInvalidProtocol:
        case ErrorCode::kNotFound:
        case ErrorCode::kKeyTooLarge:
        case ErrorCode::kValueTooLarge:
        case ErrorCode::kRequestTooLarge:
        case ErrorCode::kIoError:
        case ErrorCode::kStorageError:
        case ErrorCode::kInternalError:
            return true;
    }
    return false;
}

}  // namespace

Status::Status(ErrorCode code, std::string message)
    : code_(code), message_(std::move(message)) {}

Status Status::success() noexcept {
    return Status(ErrorCode::kOk, std::string{});
}

Status Status::error(ErrorCode code, std::string_view message) {
    if (code == ErrorCode::kOk || !is_known_error_code(code)) {
        code = ErrorCode::kInternalError;
    }
    return Status(code, std::string(message));
}

bool Status::ok() const noexcept {
    return code_ == ErrorCode::kOk;
}

Status::operator bool() const noexcept {
    return ok();
}

ErrorCode Status::code() const noexcept {
    return code_;
}

const std::string& Status::message() const noexcept {
    return message_;
}

std::string Status::to_string() const {
    std::string result(error_code_to_string(code_));
    if (!message_.empty()) {
        result += ": ";
        result += message_;
    }
    return result;
}

}  // namespace dkvstore
