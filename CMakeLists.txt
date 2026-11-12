cmake_minimum_required(VERSION 3.20)
project(quant_opt LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 1. Use the bundled Eigen 5.0.1 in external/
add_subdirectory(external/eigen-5.0.1 EXCLUDE_FROM_ALL)

# 2. Core header-only optimization library
add_library(opt_core INTERFACE)
target_include_directories(opt_core INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(opt_core INTERFACE Eigen3::Eigen)

# 3. Compiler warnings for clean code
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(opt_core INTERFACE -Wall -Wextra -Wpedantic)
endif()

# 4. Examples
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/examples/benchmark_run.cpp")
    add_executable(run_benchmarks src/examples/benchmark_run.cpp)
    target_link_libraries(run_benchmarks PRIVATE opt_core)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/examples/test_eigen.cpp")
    add_executable(test_eigen src/examples/test_eigen.cpp)
    target_link_libraries(test_eigen PRIVATE opt_core)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/examples/run_de.cpp")
    add_executable(run_de src/examples/run_de.cpp)
    target_link_libraries(run_de PRIVATE opt_core)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/examples/run_pso.cpp")
    add_executable(run_pso src/examples/run_pso.cpp)
    target_link_libraries(run_pso PRIVATE opt_core)
endif()
