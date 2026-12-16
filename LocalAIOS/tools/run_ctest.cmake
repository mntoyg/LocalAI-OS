if(NOT DEFINED TEST_BUILD_DIR OR NOT EXISTS "${TEST_BUILD_DIR}")
    message(FATAL_ERROR "TEST_BUILD_DIR must name an existing CMake build directory")
endif()

set(test_command ctest --test-dir "${TEST_BUILD_DIR}")
if(DEFINED TEST_CONFIG AND NOT TEST_CONFIG STREQUAL "")
    list(APPEND test_command -C "${TEST_CONFIG}")
endif()

execute_process(
    COMMAND ${test_command} -N
    RESULT_VARIABLE list_result
    OUTPUT_VARIABLE list_output
    ERROR_VARIABLE list_error
)
if(NOT list_result EQUAL 0)
    message(FATAL_ERROR "CTest could not list tests: ${list_error}")
endif()

string(REGEX MATCH "Total Tests:[ \t]*([0-9]+)" total_tests_match "${list_output}")
if(NOT total_tests_match OR CMAKE_MATCH_1 STREQUAL "0")
    message(FATAL_ERROR "CTest found no registered tests in ${TEST_BUILD_DIR}")
endif()

message(STATUS "Registered CTest tests: ${CMAKE_MATCH_1}")
execute_process(
    COMMAND ${test_command} --output-on-failure
    RESULT_VARIABLE test_result
)
if(NOT test_result EQUAL 0)
    message(FATAL_ERROR "CTest failed with exit code ${test_result}")
endif()
