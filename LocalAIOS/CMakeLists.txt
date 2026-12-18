cmake_minimum_required(VERSION 3.10)
project(LocalAIOS)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

find_package(yaml-cpp CONFIG REQUIRED)

add_executable(LocalAIOS
    main.cpp
    src/cli/CLI.cpp
    src/core/Kernel.cpp
    src/core/SchedulerPolicy.cpp
    src/core/SchedulerV2.cpp
    src/core/Task.cpp
    src/plugin/PluginLoader.cpp
    src/utils/Config.cpp
    src/memory/Allocator.cpp
    src/memory/Sandbox.cpp
    src/memory/MemoryManager.cpp
    src/utils/Logger.cpp
    src/utils/Console.cpp
    src/kernel/Syscall.cpp
)
target_link_libraries(LocalAIOS PRIVATE ${CMAKE_DL_LIBS} yaml-cpp::yaml-cpp)

# Standalone unit tests, no external framework.
enable_testing()

add_executable(memory_test
    tests/memory_test.cpp
    src/memory/Allocator.cpp
    src/memory/Sandbox.cpp
    src/memory/MemoryManager.cpp
    src/utils/Console.cpp
)

add_test(NAME memory COMMAND memory_test)

add_executable(scheduler_v2_test
    tests/scheduler_v2_test.cpp
    src/core/SchedulerPolicy.cpp
    src/core/SchedulerV2.cpp
    src/core/Task.cpp
    src/plugin/PluginLoader.cpp
    src/utils/Console.cpp
)
target_link_libraries(scheduler_v2_test PRIVATE ${CMAKE_DL_LIBS})

add_test(NAME scheduler_v2 COMMAND scheduler_v2_test)

add_executable(policy_test
    tests/policy_test.cpp
    src/core/SchedulerPolicy.cpp
    src/core/SchedulerV2.cpp
    src/core/Task.cpp
    src/plugin/PluginLoader.cpp
    src/utils/Console.cpp
)
target_link_libraries(policy_test PRIVATE ${CMAKE_DL_LIBS})

add_test(NAME policy COMMAND policy_test)

add_library(example_scheduler_plugin MODULE plugins/example_scheduler_plugin.cpp)
add_library(sample_scheduler_plugin MODULE tests/plugins/sample_scheduler_plugin.cpp)
add_library(incompatible_scheduler_plugin MODULE tests/plugins/incompatible_scheduler_plugin.cpp)
add_library(invalid_result_scheduler_plugin MODULE tests/plugins/invalid_result_scheduler_plugin.cpp)
add_library(missing_entry_scheduler_plugin MODULE tests/plugins/missing_entry_scheduler_plugin.cpp)
add_library(failed_init_scheduler_plugin MODULE tests/plugins/failed_init_scheduler_plugin.cpp)
add_library(short_api_scheduler_plugin MODULE tests/plugins/short_api_scheduler_plugin.cpp)
add_library(missing_callback_scheduler_plugin MODULE tests/plugins/missing_callback_scheduler_plugin.cpp)
add_library(nonzero_status_scheduler_plugin MODULE tests/plugins/nonzero_status_scheduler_plugin.cpp)
add_library(throwing_select_scheduler_plugin MODULE tests/plugins/throwing_select_scheduler_plugin.cpp)

foreach(plugin_target IN ITEMS
        example_scheduler_plugin
        sample_scheduler_plugin
        incompatible_scheduler_plugin
        invalid_result_scheduler_plugin
        missing_entry_scheduler_plugin
        failed_init_scheduler_plugin
        short_api_scheduler_plugin
        missing_callback_scheduler_plugin
        nonzero_status_scheduler_plugin
        throwing_select_scheduler_plugin)
    target_include_directories(${plugin_target} PRIVATE include)
    set_target_properties(${plugin_target} PROPERTIES CXX_STANDARD 17)
endforeach()

add_executable(plugin_loader_test
    tests/plugin_loader_test.cpp
    src/plugin/PluginLoader.cpp
    src/core/SchedulerPolicy.cpp
    src/core/SchedulerV2.cpp
    src/core/Task.cpp
    src/utils/Console.cpp
)
target_include_directories(plugin_loader_test PRIVATE include)
target_link_libraries(plugin_loader_test PRIVATE ${CMAKE_DL_LIBS})
add_test(NAME plugin_loader COMMAND plugin_loader_test
    $<TARGET_FILE:sample_scheduler_plugin>
    $<TARGET_FILE:incompatible_scheduler_plugin>
    $<TARGET_FILE:invalid_result_scheduler_plugin>
    $<TARGET_FILE:missing_entry_scheduler_plugin>
    $<TARGET_FILE:failed_init_scheduler_plugin>
    $<TARGET_FILE:short_api_scheduler_plugin>
    $<TARGET_FILE:missing_callback_scheduler_plugin>
    $<TARGET_FILE:nonzero_status_scheduler_plugin>
    $<TARGET_FILE:throwing_select_scheduler_plugin>
    ${CMAKE_CURRENT_BINARY_DIR}/missing_scheduler_plugin${CMAKE_SHARED_LIBRARY_SUFFIX}
)

add_executable(config_test
    tests/config_test.cpp
    src/utils/Config.cpp
)
target_include_directories(config_test PRIVATE include)
target_link_libraries(config_test PRIVATE yaml-cpp::yaml-cpp)
add_test(NAME config COMMAND config_test)

add_executable(cli_test
    tests/cli_test.cpp
    src/utils/Config.cpp
)
target_include_directories(cli_test PRIVATE include)
target_link_libraries(cli_test PRIVATE yaml-cpp::yaml-cpp)
add_test(NAME cli COMMAND cli_test)

add_test(NAME startup_cli COMMAND ${CMAKE_COMMAND}
    -DLOCALAIOS_APP=$<TARGET_FILE:LocalAIOS>
    -DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/startup-cli-test
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/startup_cli_test.cmake
)
