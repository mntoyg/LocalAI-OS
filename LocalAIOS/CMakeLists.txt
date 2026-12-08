cmake_minimum_required(VERSION 3.10)
project(LocalAIOS)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

add_executable(LocalAIOS
    main.cpp
    src/cli/CLI.cpp
    src/core/Kernel.cpp
    src/core/SchedulerPolicy.cpp
    src/core/SchedulerV2.cpp
    src/core/Task.cpp
    src/memory/Allocator.cpp
    src/memory/Sandbox.cpp
    src/memory/MemoryManager.cpp
    src/utils/Logger.cpp
    src/utils/Console.cpp
    src/kernel/Syscall.cpp
)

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
    src/utils/Console.cpp
)

add_test(NAME scheduler_v2 COMMAND scheduler_v2_test)

add_executable(policy_test
    tests/policy_test.cpp
    src/core/SchedulerPolicy.cpp
    src/core/SchedulerV2.cpp
    src/core/Task.cpp
    src/utils/Console.cpp
)

add_test(NAME policy COMMAND policy_test)
