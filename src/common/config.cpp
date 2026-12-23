#include "dkvstore/common/config.h"

#include <utility>

namespace dkvstore {

Status Config::define(std::string key,
                      std::string default_value,
                      Validator validator) {
    if (key.empty()) {
        return Status::error(ErrorCode::kInvalidArgument,
                             "configuration key must not be empty");
    }
    if (entries_.find(key) != entries_.end()) {
        return Status::error(ErrorCode::kInvalidArgument,
                             "configuration key already defined: " + key);
    }

    if (validator) {
        Status validation = validator(default_value);
        if (!validation.ok()) {
            return validation;
        }
    }

    const bool inserted =
        entries_
            .emplace(std::move(key),
                     Entry{std::move(default_value), std::move(validator)})
            .second;
    if (!inserted) {
        return Status::error(ErrorCode::kInvalidArgument,
                             "configuration key already defined");
    }
    return Status::success();
}

Status Config::set(const std::string& key, std::string value) {
    if (key.empty()) {
        return Status::error(ErrorCode::kInvalidArgument,
                             "configuration key must not be empty");
    }

    Validator validator;
    {
        const auto found = entries_.find(key);
        if (found == entries_.end()) {
            return Status::error(ErrorCode::kInvalidArgument,
                                 "configuration key is not defined: " + key);
        }
        validator = found->second.validator;
    }

    if (validator) {
        Status validation = validator(value);
        if (!validation.ok()) {
            return validation;
        }
    }

    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        return Status::error(ErrorCode::kInvalidArgument,
                             "configuration key is not defined: " + key);
    }
    found->second.value = std::move(value);
    return Status::success();
}

Status Config::get(const std::string& key, std::string& value) const {
    if (key.empty()) {
        return Status::error(ErrorCode::kInvalidArgument,
                             "configuration key must not be empty");
    }
    const auto found = entries_.find(key);
    if (found == entries_.end()) {
        return Status::error(ErrorCode::kInvalidArgument,
                             "configuration key is not defined: " + key);
    }

    std::string temporary = found->second.value;
    value = std::move(temporary);
    return Status::success();
}

}  // namespace dkvstore
