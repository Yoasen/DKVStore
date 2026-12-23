#include "dkvstore/common/error_code.h"

namespace dkvstore {

std::string_view error_code_to_string(ErrorCode code) noexcept {
    switch (code) {
        case ErrorCode::kOk:
            return "OK";
        case ErrorCode::kInvalidArgument:
            return "INVALID_ARGUMENT";
        case ErrorCode::kInvalidProtocol:
            return "INVALID_PROTOCOL";
        case ErrorCode::kNotFound:
            return "NOT_FOUND";
        case ErrorCode::kKeyTooLarge:
            return "KEY_TOO_LARGE";
        case ErrorCode::kValueTooLarge:
            return "VALUE_TOO_LARGE";
        case ErrorCode::kRequestTooLarge:
            return "REQUEST_TOO_LARGE";
        case ErrorCode::kIoError:
            return "IO_ERROR";
        case ErrorCode::kStorageError:
            return "STORAGE_ERROR";
        case ErrorCode::kInternalError:
            return "INTERNAL_ERROR";
    }
    return "UNKNOWN";
}

}  // namespace dkvstore
