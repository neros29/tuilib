cmake_minimum_required(VERSION 3.15...3.28)
project(tuilib LANGUAGES CXX)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
option(BUILD_PYTHON_BINDINGS "Build the Python pybind11 module (tuilib)" ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(SOURCE_KEYS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data")
set(GENERATED_KEY_FILES
    "${SOURCE_KEYS_DIR}/key_types.def"
    "${SOURCE_KEYS_DIR}/keys.def"
    "${SOURCE_KEYS_DIR}/unique_keys.def"
)
add_custom_command(
    OUTPUT ${GENERATED_KEY_FILES}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${SOURCE_KEYS_DIR}"
    COMMAND "${Python3_EXECUTABLE}"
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
set_target_properties(tuilib PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)
target_compile_features(tuilib PRIVATE cxx_std_17)

target_sources(tuilib PRIVATE ${GENERATED_KEY_FILES})

target_include_directories(tuilib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SOURCE_KEYS_DIR}
)
target_link_libraries(tuilib PUBLIC utf8proc tinfo)

if(BUILD_PYTHON_BINDINGS)
    set(TUI_PYTHON_VERSION "3" CACHE STRING "Target Python version")
    message(STATUS "Targeting Python version: ${TUI_PYTHON_VERSION}")

    find_package(Python3 ${TUI_PYTHON_VERSION} REQUIRED COMPONENTS Interpreter Development)
    set(pybind11_PYTHON_VERSION ${TUI_PYTHON_VERSION})
    find_package(pybind11 CONFIG REQUIRED)

    pybind11_add_module(pytui src/binding.cpp)
    set_target_properties(pytui PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
    )
    target_link_libraries(pytui PRIVATE tuilib)
    target_compile_definitions(tuilib PRIVATE VERSION_INFO="0.0.1")
endif()

# --- 3. Native C++ Integration Demo (C++20) ---
add_executable(integration_demo demos/integration_demo.cpp)
set_target_properties(integration_demo PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
target_compile_features(integration_demo PRIVATE cxx_std_20)
target_link_libraries(integration_demo PRIVATE tuilib)

# --- 4. Google Test Setup (C++20) ---
include(CTest)
if(BUILD_TESTING)
    find_package(GTest REQUIRED)
    include(GoogleTest)

    add_executable(unit_tests_input
        tests/cpp/test_input_parser.cpp
        tests/cpp/test_utils.cpp
        tests/cpp/test_main.cpp
        tests/cpp/test_render.cpp
    )
    set_target_properties(unit_tests_input PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
    )
    target_compile_features(unit_tests_input PRIVATE cxx_std_20)

    target_link_libraries(unit_tests_input
        PRIVATE
            GTest::gtest_main
            tuilib
    )

    gtest_discover_tests(unit_tests_input)
endif()
