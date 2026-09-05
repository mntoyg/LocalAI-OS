cmake_minimum_required(VERSION 3.10)
project(LocalAIOS)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

add_executable(LocalAIOS
    main.cpp
    src/cli/CLI.cpp
    src/core/Kernel.cpp
    src/core/SchedulerV2.cpp
    src/core/Task.cpp
    src/utils/Logger.cpp
    src/utils/Console.cpp
    src/kernel/Syscall.cpp
)
