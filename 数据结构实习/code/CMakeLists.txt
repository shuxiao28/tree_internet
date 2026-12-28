cmake_minimum_required(VERSION 3.16)

project(dynamic_mst_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(mst_core STATIC
    src/animation_playback.cpp
    src/dynamic_mst.cpp
    src/graph.cpp
    src/graph_generator.cpp
    src/graph_io.cpp
    src/mst.cpp
    src/second_mst.cpp
    src/reliability.cpp
)

target_include_directories(mst_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if (MSVC)
    target_compile_options(mst_core PRIVATE /W4)
else()
    target_compile_options(mst_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(mst_demo src/main.cpp)
target_link_libraries(mst_demo PRIVATE mst_core)

add_executable(mst_benchmark src/benchmark_main.cpp)
target_link_libraries(mst_benchmark PRIVATE mst_core)

enable_testing()
add_executable(test_core tests/test_core.cpp)
target_link_libraries(test_core PRIVATE mst_core)
add_test(NAME core COMMAND test_core)

option(MST_BUILD_GUI "Build the Qt6 Widgets GUI when Qt6 is available" ON)
if (MST_BUILD_GUI)
    find_package(Qt6 QUIET COMPONENTS Widgets)
    if (Qt6_FOUND)
        add_subdirectory(gui)
    else()
        message(STATUS "Qt6 Widgets not found. GUI target skipped; install Qt6 or pass -DMST_BUILD_GUI=OFF.")
    endif()
endif()
