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
