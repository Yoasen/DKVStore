find_package(GTest CONFIG REQUIRED)

add_test(NAME dkvstore_bootstrap_smoke COMMAND dkvstore_bootstrap)
set_tests_properties(dkvstore_bootstrap_smoke PROPERTIES
    PASS_REGULAR_EXPRESSION "DKVStore bootstrap OK"
)

add_subdirectory(unit)
