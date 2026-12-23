#include "dkvstore/common/buffer.h"

#include <cstring>
#include <stdexcept>

namespace dkvstore {

Buffer::Buffer(const void* data, std::size_t size) {
    if (size == 0) {
        return;
    }
    if (data == nullptr) {
        throw std::invalid_argument(
            "Buffer data must not be null when size is non-zero");
    }
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    data_.assign(bytes, bytes + size);
}

void Buffer::append(const void* data, std::size_t size) {
    if (size == 0) {
        return;
    }
    if (data == nullptr) {
        throw std::invalid_argument(
            "Buffer append data must not be null when size is non-zero");
    }
    if (size > data_.max_size() - data_.size()) {
        throw std::length_error("Buffer append exceeds maximum size");
    }

    const auto* bytes = static_cast<const std::uint8_t*>(data);
    data_.insert(data_.end(), bytes, bytes + size);
}

void Buffer::append(const Buffer& other) {
    if (&other == this) {
        if (other.size() > data_.max_size() - data_.size()) {
            throw std::length_error("Buffer append exceeds maximum size");
        }
        Buffer snapshot(*this);
        append(snapshot.data(), snapshot.size());
        return;
    }
    append(other.data(), other.size());
}

void Buffer::resize(std::size_t new_size) {
    data_.resize(new_size);
}

void Buffer::reserve(std::size_t new_capacity) {
    data_.reserve(new_capacity);
}

void Buffer::clear() noexcept {
    data_.clear();
}

const std::uint8_t* Buffer::data() const noexcept {
    return data_.data();
}

std::uint8_t* Buffer::data() noexcept {
    return data_.data();
}

std::size_t Buffer::size() const noexcept {
    return data_.size();
}

std::size_t Buffer::capacity() const noexcept {
    return data_.capacity();
}

bool Buffer::empty() const noexcept {
    return data_.empty();
}

}  // namespace dkvstore
