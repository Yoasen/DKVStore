#include "dkvstore/common/buffer.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

namespace dkvstore {
namespace {


TEST(BufferTest, DefaultConstructedBufferIsEmpty) {
    Buffer buffer;
    EXPECT_TRUE(buffer.empty());
    EXPECT_EQ(buffer.size(), 0u);
}

TEST(BufferTest, ConstructionNullBehavior) {
    EXPECT_NO_THROW(Buffer(nullptr, 0));
    EXPECT_THROW(Buffer(nullptr, 1), std::invalid_argument);
}

TEST(BufferTest, ConstructsFromBinaryDataIncludingNul) {
    const std::uint8_t bytes[] = {0x00, 0x01, 0x00, 0xff, 0x7f};
    Buffer buffer(bytes, sizeof(bytes));
    ASSERT_EQ(buffer.size(), sizeof(bytes));
    EXPECT_EQ(std::memcmp(buffer.data(), bytes, sizeof(bytes)), 0);
}

TEST(BufferTest, CopyConstructorCreatesIndependentStorage) {
    const std::uint8_t bytes[] = {0x00, 0x01, 0x02};
    Buffer original(bytes, sizeof(bytes));
    Buffer copy(original);

    const std::uint8_t extra = 0xaa;
    original.append(&extra, 1);

    ASSERT_EQ(copy.size(), sizeof(bytes));
    EXPECT_EQ(std::memcmp(copy.data(), bytes, sizeof(bytes)), 0);
    ASSERT_EQ(original.size(), sizeof(bytes) + 1);
    EXPECT_EQ(original.data()[sizeof(bytes)], extra);
}

TEST(BufferTest, MoveTransfersContentAndLeavesUsableObject) {
    const std::uint8_t bytes[] = {0x00, 0x01, 0x02, 0x03};
    Buffer source(bytes, sizeof(bytes));
    Buffer moved(std::move(source));

    ASSERT_EQ(moved.size(), sizeof(bytes));
    EXPECT_EQ(std::memcmp(moved.data(), bytes, sizeof(bytes)), 0);

    source.clear();
    source.append(bytes, 2);
    ASSERT_EQ(source.size(), 2u);
    EXPECT_EQ(source.data()[0], 0x00);
    EXPECT_EQ(source.data()[1], 0x01);
}

TEST(BufferTest, ResizeReserveAndClear) {
    Buffer buffer;
    buffer.reserve(32);
    EXPECT_GE(buffer.capacity(), 32u);
    EXPECT_TRUE(buffer.empty());

    const std::uint8_t bytes[] = {1, 2, 3};
    buffer.append(bytes, sizeof(bytes));
    buffer.resize(5);
    ASSERT_EQ(buffer.size(), 5u);
    EXPECT_EQ(buffer.data()[3], 0);
    EXPECT_EQ(buffer.data()[4], 0);

    buffer.resize(2);
    ASSERT_EQ(buffer.size(), 2u);
    EXPECT_EQ(buffer.data()[0], 1);
    EXPECT_EQ(buffer.data()[1], 2);

    const std::size_t preserved_capacity = buffer.capacity();
    buffer.clear();
    EXPECT_TRUE(buffer.empty());
    EXPECT_EQ(buffer.size(), 0u);
    EXPECT_EQ(buffer.capacity(), preserved_capacity);
}

TEST(BufferTest, AppendIsBinarySafeAndNullZeroIsNoOp) {
    const std::uint8_t bytes[] = {0x00, 0x01, 0x00, 0x02};
    Buffer buffer;
    buffer.append(bytes, sizeof(bytes));
    buffer.append(nullptr, 0);
    ASSERT_EQ(buffer.size(), sizeof(bytes));
    EXPECT_EQ(std::memcmp(buffer.data(), bytes, sizeof(bytes)), 0);
}

TEST(BufferTest, AppendNullWithNonZeroSizeThrows) {
    Buffer buffer;
    EXPECT_THROW(buffer.append(nullptr, 1), std::invalid_argument);
    EXPECT_TRUE(buffer.empty());
}

TEST(BufferTest, AppendOverflowIsCheckedBeforeModification) {
    Buffer buffer;
    const std::uint8_t byte = 0x42;
    buffer.append(&byte, 1);

    EXPECT_THROW(buffer.append(&byte, std::numeric_limits<std::size_t>::max()),
                 std::length_error);
    ASSERT_EQ(buffer.size(), 1u);
    EXPECT_EQ(buffer.data()[0], 0x42);
}

TEST(BufferTest, AppendGrowsAndPreservesContent) {
    Buffer buffer;
    std::vector<std::uint8_t> expected;
    for (int i = 0; i < 1024; ++i) {
        const auto byte = static_cast<std::uint8_t>(i % 251);
        buffer.append(&byte, 1);
        expected.push_back(byte);
    }

    ASSERT_EQ(buffer.size(), expected.size());
    EXPECT_EQ(std::memcmp(buffer.data(), expected.data(), expected.size()), 0);
}

TEST(BufferTest, AppendOtherBufferCopiesItsContent) {
    const std::uint8_t bytes[] = {0x00, 0x10, 0x20};
    Buffer source(bytes, sizeof(bytes));
    Buffer target;
    target.append(source);

    ASSERT_EQ(target.size(), sizeof(bytes));
    EXPECT_EQ(std::memcmp(target.data(), bytes, sizeof(bytes)), 0);
}

TEST(BufferTest, SelfAppendWithReallocationPreservesContent) {
    const std::uint8_t seed[] = {0x00, 0x01, 0x02};
    Buffer buffer(seed, sizeof(seed));
    std::vector<std::uint8_t> expected(seed, seed + sizeof(seed));

    for (int iteration = 0; iteration < 6; ++iteration) {
        const std::vector<std::uint8_t> snapshot(expected.begin(),
                                                 expected.end());
        expected.insert(expected.end(), snapshot.begin(), snapshot.end());
        buffer.append(buffer);

        ASSERT_EQ(buffer.size(), expected.size());
        ASSERT_EQ(std::memcmp(buffer.data(), expected.data(),
                              expected.size()),
                  0);
    }
}

TEST(BufferTest, SelfAppendOfEmptyBufferIsNoOp) {
    Buffer buffer;
    buffer.append(buffer);
    EXPECT_TRUE(buffer.empty());
    EXPECT_EQ(buffer.size(), 0u);
}

}  // namespace
}  // namespace dkvstore
