cmake_minimum_required(VERSION 3.16)
project(car_hmi_rag_agent_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# On Windows/MinGW with limited RAM, compiling GoogleTest's unity file
# (gtest-all.cc) can hit cc1plus out-of-memory. Default to the lightweight
# drop-in runner on Windows; Linux/macOS and CI use real GoogleTest.
if(WIN32)
    set(_default_gtest OFF)
else()
    set(_default_gtest ON)
endif()
option(USE_GTEST "Build unit tests with GoogleTest" ${_default_gtest})
option(BUILD_GUI "Build the Qt Quick HMI dashboard if Qt6 Quick is found" ON)

add_library(hmi_controller src/hmi_controller.cpp)
target_include_directories(hmi_controller PUBLIC src)

add_executable(hmi_demo demo/main.cpp)
target_link_libraries(hmi_demo PRIVATE hmi_controller)

add_executable(hmi_harness harness/main.cpp)
target_link_libraries(hmi_harness PRIVATE hmi_controller)
target_compile_definitions(hmi_harness PRIVATE
    SCENARIO_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scenarios")

# Optional Qt Quick (QML) Car Infotainment GUI (skipped automatically in headless CI).
if(BUILD_GUI)
    find_package(Qt6 COMPONENTS Quick QuickControls2 QUIET)
    if(Qt6_FOUND)
        qt_standard_project_setup(REQUIRES 6.5)
        qt_add_executable(hmi_gui
            gui/main.cpp
            gui/hmi_bridge.h
            gui/hmi_bridge.cpp
        )
        qt_add_qml_module(hmi_gui
            URI CarHmi
            VERSION 1.0
            QML_FILES gui/Main.qml
        )
        target_link_libraries(hmi_gui PRIVATE hmi_controller Qt6::Quick Qt6::QuickControls2)
        target_compile_definitions(hmi_gui PRIVATE
            HMI_PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
        message(STATUS "Qt6 Quick found — building hmi_gui dashboard")
    else()
        message(STATUS "Qt6 Quick not found — skipping hmi_gui dashboard")
    endif()
endif()

enable_testing()
add_executable(hmi_tests tests/test_hmi_controller.cpp)

if(USE_GTEST)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(googletest)
    target_link_libraries(hmi_tests PRIVATE hmi_controller GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(hmi_tests)
else()
    target_compile_definitions(hmi_tests PRIVATE USE_MINI_GTEST)
    target_link_libraries(hmi_tests PRIVATE hmi_controller)
    add_test(NAME unit_tests COMMAND hmi_tests)
endif()

add_test(NAME scenarios COMMAND hmi_harness)

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(
        NAME rag_and_agent
        COMMAND ${Python3_EXECUTABLE} -m unittest discover -s "${CMAKE_CURRENT_SOURCE_DIR}/tests" -p "test_*.py" -v
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endif()
