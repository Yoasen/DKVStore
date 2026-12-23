#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace dkvstore {

// An owning, binary-safe byte buffer. It does not add a NUL terminator and
// treats data as bytes plus explicit lengths.
//
// Buffer itself is not synchronized. const Buffer instances may be read
// concurrently when no thread mutates the object.
class Buffer {
public:
    Buffer() = default;
    // size > 0 with data == nullptr throws std::invalid_argument.
    Buffer(const void* data, std::size_t size);

    Buffer(const Buffer&) = default;
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(const Buffer&) = default;
    Buffer& operator=(Buffer&&) noexcept = default;
    ~Buffer() = default;

    // The input range must not overlap this Buffer's own storage. Use the
    // Buffer overload for self-append. nullptr with size == 0 is a no-op;
    // nullptr with size > 0 throws std::invalid_argument; an impossible
    // size throws std::length_error before the buffer is modified.
    void append(const void* data, std::size_t size);
    void append(const Buffer& other);

    void resize(std::size_t new_size);
    void reserve(std::size_t new_capacity);
    void clear() noexcept;

    const std::uint8_t* data() const noexcept;
    std::uint8_t* data() noexcept;
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;

private:
    std::vector<std::uint8_t> data_;
};

}  // namespace dkvstore
