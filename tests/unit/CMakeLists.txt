add_executable(dkvstore_bootstrap_tests
    bootstrap_test.cpp
)

target_link_libraries(dkvstore_bootstrap_tests PRIVATE GTest::gtest_main)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dkvstore_bootstrap_tests PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

include(GoogleTest)
gtest_discover_tests(dkvstore_bootstrap_tests)
