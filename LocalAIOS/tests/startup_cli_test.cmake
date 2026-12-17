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

function(run_sleep_boundary_test name command expected_message expected_dispatch)
    file(WRITE "${TEST_WORK_DIR}/${name}.txt" "${command}\nq\n")
    execute_process(
        COMMAND "${LOCALAIOS_APP}"
        INPUT_FILE "${TEST_WORK_DIR}/${name}.txt"
        WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
        TIMEOUT 10
    )
    if(NOT "${result}" STREQUAL "0")
        message(FATAL_ERROR
            "${name}: expected exit 0, got ${result}; output=${output}; stderr=${error}")
    endif()
    if(expected_message AND NOT "${output}" MATCHES "${expected_message}")
        message(FATAL_ERROR
            "${name}: expected diagnostic '${expected_message}'; output=${output}; stderr=${error}")
    endif()
    if(expected_dispatch AND NOT "${output}" MATCHES "Task 1 sleeping for 2147483647 ticks")
        message(FATAL_ERROR
            "${name}: INT_MAX ticks were not dispatched; output=${output}; stderr=${error}")
    endif()
    if(NOT expected_dispatch AND "${output}" MATCHES "Task 1 sleeping for")
        message(FATAL_ERROR
            "${name}: invalid sleep ticks reached the scheduler; output=${output}")
    endif()
endfunction()

run_sleep_boundary_test("sleep-int-max" "sleep 1 2147483647" "" TRUE)
run_sleep_boundary_test("sleep-zero" "sleep 1 0"
    "sleep: ticks must be between 1 and 2147483647" FALSE)
run_sleep_boundary_test("sleep-negative" "sleep 1 -1"
    "sleep: ticks must be between 1 and 2147483647" FALSE)
run_sleep_boundary_test("sleep-malformed" "sleep 1 invalid"
    "sleep: ticks must be between 1 and 2147483647" FALSE)
run_sleep_boundary_test("sleep-int-overflow" "sleep 1 2147483648"
    "sleep: ticks must be between 1 and 2147483647" FALSE)

file(WRITE "${TEST_WORK_DIR}/task-id-max.txt"
    "sleep 2147483647 1\nwake 2147483647\nkill 2147483647\n"
    "kill -9 2147483647\nwake 0\n"
    "alloc 2147483647 1\nfree 2147483647 0\n"
    "touch 2147483647 0 1\nquota 2147483647 1\nq\n")
execute_process(
    COMMAND "${LOCALAIOS_APP}"
    INPUT_FILE "${TEST_WORK_DIR}/task-id-max.txt"
    WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
    RESULT_VARIABLE task_id_max_result
    OUTPUT_VARIABLE task_id_max_output
    ERROR_VARIABLE task_id_max_error
    TIMEOUT 10
)
if(NOT "${task_id_max_result}" STREQUAL "0" OR
   "${task_id_max_output}" MATCHES "pid must be between")
    message(FATAL_ERROR
        "INT_MAX should be accepted for all task commands; status=${task_id_max_result}; output=${task_id_max_output}; stderr=${task_id_max_error}")
endif()

file(WRITE "${TEST_WORK_DIR}/task-id-invalid.txt"
    "sleep 2147483648 1\nwake 2147483648\nkill 2147483648\n"
    "kill -9 2147483648\n"
    "alloc 2147483648 1\nfree 2147483648 0\n"
    "touch 2147483648 0 1\nquota 2147483648 1\n"
    "sleep -1 1\nwake -1\nkill -1\nkill -9 -1\nalloc -1 1\n"
    "free -1 0\ntouch -1 0 1\nquota -1 1\nq\n")
execute_process(
    COMMAND "${LOCALAIOS_APP}"
    INPUT_FILE "${TEST_WORK_DIR}/task-id-invalid.txt"
    WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
    RESULT_VARIABLE task_id_invalid_result
    OUTPUT_VARIABLE task_id_invalid_output
    ERROR_VARIABLE task_id_invalid_error
    TIMEOUT 10
)
string(REGEX MATCHALL "pid must be between 0 and 2147483647"
    task_id_range_errors "${task_id_invalid_output}")
list(LENGTH task_id_range_errors task_id_range_error_count)
if(NOT "${task_id_invalid_result}" STREQUAL "0" OR
   NOT task_id_range_error_count EQUAL 16)
    message(FATAL_ERROR
        "out-of-range and negative task IDs should be rejected before dispatch; status=${task_id_invalid_result}; errors=${task_id_range_error_count}; output=${task_id_invalid_output}; stderr=${task_id_invalid_error}")
endif()

file(WRITE "${TEST_WORK_DIR}/run-then-eof.txt" "run\n")
execute_process(
    COMMAND "${LOCALAIOS_APP}"
    INPUT_FILE "${TEST_WORK_DIR}/run-then-eof.txt"
    WORKING_DIRECTORY "${TEST_WORK_DIR}/no-default-config"
    RESULT_VARIABLE eof_result
    OUTPUT_VARIABLE eof_output
    ERROR_VARIABLE eof_error
    TIMEOUT 10
)
if(NOT "${eof_result}" STREQUAL "0")
    message(FATAL_ERROR
        "run followed by EOF: expected exit 0, got ${eof_result}; stderr=${eof_error}")
endif()
if(NOT "${eof_output}${eof_error}" MATCHES "Scheduler stopped\\.")
    message(FATAL_ERROR
        "run followed by EOF: scheduler did not stop cleanly; output=${eof_output}; stderr=${eof_error}")
endif()
string(REGEX MATCHALL "LocalAIOS >" eof_prompts "${eof_output}")
list(LENGTH eof_prompts eof_prompt_count)
if(NOT eof_prompt_count EQUAL 3)
    message(FATAL_ERROR
        "run followed by EOF: expected exactly 3 prompts, got ${eof_prompt_count}; output=${eof_output}")
endif()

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
