#include <gtest/gtest.h>

#include <string_view>

static_assert(__cplusplus >= 201703L, "DKVStore requires C++17 or newer");

TEST(BootstrapTest, Cxx17StandardLibraryIsAvailable) {
    constexpr std::string_view project_name = "DKVStore";
    EXPECT_EQ(project_name, "DKVStore");
    EXPECT_EQ(project_name.substr(0, 3), "DKV");
}
