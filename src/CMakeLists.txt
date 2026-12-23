add_executable(dkvstore_bootstrap
    bootstrap_main.cpp
)

set_target_properties(dkvstore_bootstrap PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dkvstore_bootstrap PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

add_library(dkvstore_common STATIC
    common/error_code.cpp
    common/status.cpp
    common/logger.cpp
    common/config.cpp
    common/buffer.cpp
)

target_include_directories(dkvstore_common PUBLIC
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(dkvstore_common PUBLIC Threads::Threads)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dkvstore_common PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()
