cmake_minimum_required(VERSION 3.20)

project(REJ_ENGINE
    VERSION 0.1.0
    DESCRIPTION "REJ Engine - A C++ Game Engine"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(rej_core STATIC
    src/core/logger.cpp
    src/core/thread_manager.cpp
    src/core/resource_manager.cpp
    src/core/file_system.cpp
    src/core/input.cpp
    src/core/timer.cpp
    src/core/application.cpp
    src/core/frame_stats.cpp
    src/core/engine_runtime.cpp
    src/core/config_manager.cpp
    src/core/event_dispatcher.cpp
    src/network/http_client.cpp
    src/network/api_client.cpp
    src/network/async_api_client.cpp
    src/network/json_value.cpp
    src/network/json_parser.cpp
    src/network/json_writer.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBCURL REQUIRED IMPORTED_TARGET libcurl)
find_package(Threads REQUIRED)

target_link_libraries(rej_core PUBLIC PkgConfig::LIBCURL Threads::Threads)
target_include_directories(rej_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_options(rej_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(rej_engine src/main.cpp)
add_executable(systems_demo examples/systems_demo/main.cpp)

foreach(target rej_engine systems_demo)
    target_link_libraries(${target} PRIVATE rej_core)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()

enable_testing()
add_subdirectory(tests)

message(STATUS "REJ ENGINE ${PROJECT_VERSION} configured")
message(STATUS "C++ Standard: C++${CMAKE_CXX_STANDARD}")
