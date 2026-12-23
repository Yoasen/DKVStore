#include <iostream>

static_assert(__cplusplus >= 201703L, "DKVStore requires C++17 or newer");

int main() {
    std::cout << "DKVStore bootstrap OK; C++ standard: " << __cplusplus << '\n';
    return 0;
}
