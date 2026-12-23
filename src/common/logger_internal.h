#pragma once

#include <cstdio>
#include <string_view>

namespace dkvstore {
namespace detail {

// Shared by the production default stderr sink and logger tests so both use
// the same best-effort write logic. This is not a public header.
bool write_stream_best_effort(std::FILE* stream,
                              std::string_view line) noexcept;

}  // namespace detail
}  // namespace dkvstore
