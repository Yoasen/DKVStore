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

add_executable(dkvstore_common_tests
    status_test.cpp
    logger_test.cpp
    config_test.cpp
    buffer_test.cpp
)

target_link_libraries(dkvstore_common_tests PRIVATE
    dkvstore_common
    GTest::gtest_main
    Threads::Threads
)

target_include_directories(dkvstore_common_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dkvstore_common_tests PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

include(GoogleTest)
gtest_discover_tests(dkvstore_bootstrap_tests)
gtest_discover_tests(dkvstore_common_tests)
