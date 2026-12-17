if(NOT DEFINED LOCALAIOS_APP OR NOT DEFINED TEST_WORK_DIR)
    message(FATAL_ERROR "LOCALAIOS_APP and TEST_WORK_DIR are required")
endif()

file(MAKE_DIRECTORY "${TEST_WORK_DIR}/no-default-config")
file(MAKE_DIRECTORY "${TEST_WORK_DIR}/auto-config/config")
file(WRITE "${TEST_WORK_DIR}/commands.txt" "os\nq\n")
file(WRITE "${TEST_WORK_DIR}/fifo.yaml" "scheduler:\n  policy: FIFO\n")
file(WRITE "${TEST_WORK_DIR}/auto-config/config/system.yaml"
    "scheduler:\n  policy: PRIORITY\n")
file(WRITE "${TEST_WORK_DIR}/plugin.yaml"
    "scheduler:\n  plugin_path: missing/plugin.dll\n")
file(WRITE "${TEST_WORK_DIR}/malformed.yaml" "scheduler: [\n")
file(WRITE "${TEST_WORK_DIR}/unknown-key.yaml" "unexpected: true\n")

function(run_cli_test name expected_status expected_output)
    execute_process(
        COMMAND "${LOCALAIOS_APP}" ${ARGN}
        INPUT_FILE "${TEST_WORK_DIR}/commands.txt"
        WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
        TIMEOUT 10
    )
    if(NOT "${result}" STREQUAL "${expected_status}")
        message(FATAL_ERROR
            "${name}: expected exit ${expected_status}, got ${result}; stderr=${error}")
    endif()
    if(NOT "${output}${error}" MATCHES "${expected_output}")
        message(FATAL_ERROR
            "${name}: output did not match '${expected_output}'; output=${output}; stderr=${error}")
    endif()
endfunction()

run_cli_test("explicit config policy" "0" "Scheduler +: FIFO"
    --config "${TEST_WORK_DIR}/fifo.yaml")
run_cli_test("default config missing" "0" "Scheduler +: CFS-lite")
run_cli_test("config plugin path fallback" "0" "CFS_LITE \\(plugin fallback\\)"
    --config "${TEST_WORK_DIR}/plugin.yaml")
run_cli_test("legacy plugin override" "0" "CFS_LITE \\(plugin fallback\\)"
    --config "${TEST_WORK_DIR}/fifo.yaml" --scheduler-plugin missing-override.dll)

execute_process(
    COMMAND "${LOCALAIOS_APP}"
    INPUT_FILE "${TEST_WORK_DIR}/commands.txt"
    WORKING_DIRECTORY "${TEST_WORK_DIR}/auto-config"
    RESULT_VARIABLE auto_config_result
    OUTPUT_VARIABLE auto_config_output
    ERROR_VARIABLE auto_config_error
    TIMEOUT 10
)
if(NOT "${auto_config_result}" STREQUAL "0" OR
   NOT "${auto_config_output}" MATCHES "Scheduler +: PRIORITY")
    message(FATAL_ERROR "default config was not loaded: ${auto_config_output}; ${auto_config_error}")
endif()

execute_process(
    COMMAND "${LOCALAIOS_APP}" --config "${TEST_WORK_DIR}/missing.yaml"
    INPUT_FILE "${TEST_WORK_DIR}/commands.txt"
    WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
    RESULT_VARIABLE missing_result
    OUTPUT_VARIABLE missing_output
    ERROR_VARIABLE missing_error
    TIMEOUT 10
)
if(missing_result STREQUAL "0" OR NOT "${missing_error}" MATCHES "Config file not found")
    message(FATAL_ERROR "missing explicit config was not rejected: ${missing_error}")
endif()

function(run_config_error_test name config_path expected_diagnostic)
    execute_process(
        COMMAND "${LOCALAIOS_APP}" --config "${config_path}"
        INPUT_FILE "${TEST_WORK_DIR}/commands.txt"
        WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
        TIMEOUT 10
    )
    if("${result}" STREQUAL "0" OR
       NOT "${error}" MATCHES "${expected_diagnostic}")
        message(FATAL_ERROR
            "${name}: startup did not fail with '${expected_diagnostic}'; stderr=${error}; stdout=${output}")
    endif()
endfunction()

run_config_error_test("malformed YAML" "${TEST_WORK_DIR}/malformed.yaml"
    "Invalid config file")
run_config_error_test("unknown config key" "${TEST_WORK_DIR}/unknown-key.yaml"
    "Unknown configuration key 'unexpected'")

execute_process(
    COMMAND "${LOCALAIOS_APP}" --invalid
    INPUT_FILE "${TEST_WORK_DIR}/commands.txt"
    WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
    RESULT_VARIABLE argument_result
    ERROR_VARIABLE argument_error
    TIMEOUT 10
)
if(NOT "${argument_result}" STREQUAL "2" OR NOT "${argument_error}" MATCHES "Usage: LocalAIOS")
    message(FATAL_ERROR "invalid CLI option was not rejected with usage: ${argument_error}")
endif()
