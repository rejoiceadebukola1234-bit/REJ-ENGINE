foreach(name math/math_tests memory/allocator_tests)
    get_filename_component(target ${name} NAME)
    add_executable(${target} ${name}.cpp)
    target_include_directories(${target} PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME ${target} COMMAND ${target})
endforeach()
