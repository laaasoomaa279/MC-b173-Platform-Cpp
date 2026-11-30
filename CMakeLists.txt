cmake_minimum_required(VERSION 3.21)
project(MC-b173-Platform-Cpp LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "MC-b173-Platform-Cpp targets Windows (Win32 + WGL + waveOut) only.")
endif()

find_package(Threads REQUIRED)

add_library(mc_b173_platform STATIC
    src/internal.hpp
    src/window.cpp
    src/opengl.cpp
    src/input.cpp
    src/clock.cpp
    src/audio.cpp
    src/api.cpp
)

target_compile_features(mc_b173_platform PUBLIC cxx_std_20)
set_target_properties(mc_b173_platform PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_include_directories(mc_b173_platform
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(mc_b173_platform
    PRIVATE
        Threads::Threads
        opengl32
        winmm
        user32
        gdi32
)

if(MSVC)
    target_compile_options(mc_b173_platform PRIVATE /W4 /permissive-)
else()
    target_compile_options(mc_b173_platform PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(PROJECT_IS_TOP_LEVEL)
    enable_testing()

    add_library(test_c_abi OBJECT tests/test_c_abi.c)
    set_target_properties(test_c_abi PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    target_include_directories(test_c_abi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    if(MSVC)
        target_compile_options(test_c_abi PRIVATE /W4)
    else()
        target_compile_options(test_c_abi PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_executable(test_clock tests/test_clock.cpp)
    target_link_libraries(test_clock PRIVATE mc_b173_platform)
    set_target_properties(test_clock PROPERTIES
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(test_clock PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_clock PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_clock COMMAND test_clock)

    add_executable(test_sandbox tests/test_sandbox.cpp)
    target_link_libraries(test_sandbox PRIVATE mc_b173_platform)
    set_target_properties(test_sandbox PROPERTIES
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(test_sandbox PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sandbox PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sandbox_smoke COMMAND test_sandbox --smoke)
endif()
