#pragma once

#include "dkvstore/common/status.h"

#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace dkvstore {

// A string-valued configuration container with per-entry validation.
//
// Config is defined during initialization and then intended to be shared as a
// const object. Concurrent calls to get() on the same const Config are safe
// only when no thread mutates it. Concurrent define()/set() with any other
// access is a data race and is unsupported. There is no internal mutex,
// shared_mutex, or freeze().
//
// Copying Config copies the current values and stored Validators; copying is
// safe only when no thread is mutating the source.
//
// A Validator receives a string_view whose storage is valid only for the
// duration of that callback; copy it into owned storage if it must outlive the
// call. Validator exceptions propagate to the caller rather than being
// converted to a Status.
class Config {
public:
    using Validator = std::function<Status(std::string_view)>;

    // Registers a key and validates its default value. A Validator must not
    // re-enter this Config instance (define, set or get), directly or
    // indirectly. On failure or exception the key is not registered.
    //
    // The Validator is stored by value. For by-value captures of mutable state,
    // changes made while validating the default argument remain in the stored
    // Validator. No general guarantee is made for reference captures,
    // shared-ownership captures, or other std::function targets.
    Status define(std::string key,
                  std::string default_value,
                  Validator validator = {});

    // Replaces an already-defined value after validation. On validation
    // failure or exception the old value is left unchanged. The Validator
    // re-entry restriction applies.
    //
    // Before validation, set() copies the stored Validator and invokes that
    // local copy. For by-value captures of mutable state, changes made during
    // set() affect only that copy and do not persist in Config; each set()
    // starts from the currently stored Validator state.
    Status set(const std::string& key, std::string value);

    // Reads the current value without invoking the Validator. On failure the
    // output parameter is left unchanged. get() does not mutate Config.
    Status get(const std::string& key, std::string& value) const;

private:
    struct Entry {
        std::string value;
        Validator validator;
    };

    std::map<std::string, Entry> entries_;
};

}  // namespace dkvstore
