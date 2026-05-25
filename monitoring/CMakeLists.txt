cmake_minimum_required(VERSION 3.10)
project(GalshanMonitor CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(galshan_monitor STATIC
    SystemMetrics.cpp
    InfluxReporter.cpp
    FrameTimer.cpp
)

target_include_directories(galshan_monitor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(ANDROID)
    # NDK provides POSIX; link Android log for optional __android_log_print use
    target_link_libraries(galshan_monitor log)
else()
    # Desktop builds (unit tests, connectivity tests)
    find_package(Threads REQUIRED)
    target_link_libraries(galshan_monitor Threads::Threads)
endif()

# -----------------------------------------------------------------------
# Standalone connectivity test binary (opt-in, not built by default)
# cmake -DBUILD_MONITOR_TEST=ON .
# -----------------------------------------------------------------------
option(BUILD_MONITOR_TEST "Build standalone InfluxDB connectivity test" OFF)
if(BUILD_MONITOR_TEST)
    add_executable(monitor_test test_main.cpp)
    target_link_libraries(monitor_test galshan_monitor)
endif()

# -----------------------------------------------------------------------
# Integration instructions (for the parent app CMakeLists.txt):
#
#   add_subdirectory(monitoring)
#   target_link_libraries(${PROJECT_NAME} galshan_monitor)
# -----------------------------------------------------------------------
