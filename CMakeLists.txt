cmake_minimum_required(VERSION 3.15)
project(tuilib LANGUAGES CXX)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
option(BUILD_PYTHON_BINDINGS "Build the Python pybind11 module (tuilib)" ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wformat=2
    )
endif()
if(BUILD_PYTHON_BINDINGS)
    find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)
    find_package(pybind11 CONFIG REQUIRED)
else()
    find_package(Python REQUIRED COMPONENTS Interpreter)
endif()
set(SOURCE_KEYS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data")
set(GENERATED_KEY_FILES
    "${SOURCE_KEYS_DIR}/key_types.def"
    "${SOURCE_KEYS_DIR}/keys.def"
    "${SOURCE_KEYS_DIR}/unique_keys.def"
)
add_custom_command(
    OUTPUT ${GENERATED_KEY_FILES}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${SOURCE_KEYS_DIR}"
    COMMAND "${Python_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_keys.py"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_keys.py"
    COMMENT "Generating key X-macro .def files in data/"
    VERBATIM
)
# --- 1. Core Library (C++17) ---
set(TUILIB_SOURCES
    src/core/impl/c_cell.cpp
    src/core/impl/c_engine.cpp
    src/core/impl/c_event_bus.cpp
    src/core/render/impl/c_render.cpp
    src/core/impl/c_surface.cpp
    src/core/impl/c_surfaces.cpp
    src/core/input_parser/impl/c_input_parser.cpp
    src/core/utils/impl/utils.cpp
    src/impl/surface.cpp
    src/drivers/impl/driver.cpp
)

add_library(tuilib STATIC ${TUILIB_SOURCES})
target_compile_features(tuilib PUBLIC cxx_std_17)

add_custom_target(generate_keys
    DEPENDS ${GENERATED_KEY_FILES}
)

add_dependencies(tuilib generate_keys)

target_include_directories(tuilib 
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SOURCE_KEYS_DIR}
)
target_link_libraries(tuilib PUBLIC utf8proc tinfo)

# Python is needed for key generation regardless of bindings.
if(BUILD_PYTHON_BINDINGS)
    pybind11_add_module(pytuilib src/binding.cpp)
    target_compile_features(pytuilib PRIVATE cxx_std_20)
    target_link_libraries(pytuilib PRIVATE tuilib)
    target_compile_definitions(pytuilib PRIVATE VERSION_INFO="v0.0.0")
endif()

# --- 3. Native C++ Integration Demo (C++20) ---
add_executable(integration_demo demos/integration_demo.cpp)
target_compile_features(integration_demo PRIVATE cxx_std_20)
target_link_libraries(integration_demo PRIVATE tuilib)

# --- 4. Google Test Setup (C++20) ---
include(CTest)
if(BUILD_TESTING)
    find_package(GTest REQUIRED)
    include(GoogleTest)

    add_executable(unit_tests
        tests/cpp/test_input_parser.cpp
        tests/cpp/test_utils.cpp
        tests/cpp/test_main.cpp
        tests/cpp/test_render.cpp
        tests/cpp/test_cell.cpp
    )
    target_compile_features(unit_tests PUBLIC cxx_std_20)

    target_link_libraries(unit_tests
        PRIVATE
            GTest::gtest_main
            tuilib
    )

    gtest_discover_tests(unit_tests)
endif()
