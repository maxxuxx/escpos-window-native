cmake_minimum_required(VERSION 3.15)

if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

project(escpos_window_native VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ESCPOS_BUILD_TESTS "Build command byte tests" ON)
option(ESCPOS_MSVC_STATIC_RUNTIME "Link the MSVC runtime statically" OFF)

if(MSVC AND ESCPOS_MSVC_STATIC_RUNTIME)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(ESCPOS_SOURCES
    src/c_api.cpp
    src/command/barcode.cpp
    src/command/cash_drawer.cpp
    src/command/core.cpp
    src/command/cut.cpp
    src/command/image.cpp
    src/command/layout.cpp
    src/command/page_mode.cpp
    src/command/qrcode.cpp
    src/command/status.cpp
    src/command/text.cpp
    src/transport/serial_transport.cpp
    src/transport/spooler_transport.cpp
    src/transport/tcp_transport.cpp
)

add_library(escpos_native SHARED ${ESCPOS_SOURCES})
add_library(escpos_native_static STATIC ${ESCPOS_SOURCES})

target_include_directories(escpos_native
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_include_directories(escpos_native_static
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(escpos_native PRIVATE ESCPOS_NATIVE_EXPORTS)
target_compile_definitions(escpos_native_static PUBLIC ESCPOS_NATIVE_STATIC)

if(MSVC)
    target_compile_options(escpos_native PRIVATE /W4)
    target_compile_options(escpos_native_static PRIVATE /W4)
endif()

if(WIN32)
    target_link_libraries(escpos_native PRIVATE ws2_32 winspool)
    target_link_libraries(escpos_native_static PUBLIC ws2_32 winspool)
endif()

if(ESCPOS_BUILD_TESTS)
    enable_testing()

    add_executable(escpos_command_tests tests/command_tests.cpp)
    target_link_libraries(escpos_command_tests PRIVATE escpos_native_static)
    target_include_directories(escpos_command_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

    add_test(NAME escpos_command_tests COMMAND escpos_command_tests)
endif()
