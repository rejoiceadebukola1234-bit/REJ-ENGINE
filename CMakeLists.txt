cmake_minimum_required(VERSION 3.20)

project(REJ_ENGINE
    VERSION 0.1.0
    DESCRIPTION "REJ Engine - A C++ Game Engine"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(rej_engine
    src/main.cpp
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

target_link_libraries(rej_engine
    PRIVATE
        PkgConfig::LIBCURL
)
target_include_directories(rej_engine
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(rej_engine
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

enable_testing()
add_subdirectory(tests)

message(STATUS "REJ ENGINE ${PROJECT_VERSION} configured")
message(STATUS "C++ Standard: C++${CMAKE_CXX_STANDARD}")
