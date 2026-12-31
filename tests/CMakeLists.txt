find_package(Threads REQUIRED)

foreach(name
        core/job_system_tests
        graphics/camera_tests
        math/math_tests
        memory/allocator_tests
        memory/pool_allocator_tests
        world/editor_scene_tests
        world/scene_tests)
    get_filename_component(target ${name} NAME)
    add_executable(${target} ${name}.cpp)
    target_include_directories(${target} PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(${target} PRIVATE Threads::Threads)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT 60)
endforeach()
