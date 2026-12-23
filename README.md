# DKVStore
A lightweight C++17 key-value storage engine with a TCP server, WAL-based persistence, and a roadmap toward distributed storage.

## Build and Test

Requirements:

- A C++17 compiler
- CMake 3.16 or newer
- Ninja for the commands below
- GoogleTest with a CMake package configuration when testing is enabled (for example, `libgtest-dev` on Ubuntu)

Run these commands from the repository root.

### Debug

```bash
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/debug --parallel
./build/debug/dkvstore_bootstrap
ctest --test-dir build/debug --output-on-failure
```

### Release

```bash
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/release --parallel
./build/release/dkvstore_bootstrap
ctest --test-dir build/release --output-on-failure
```

Set `-DBUILD_TESTING=OFF` to build without GoogleTest.
