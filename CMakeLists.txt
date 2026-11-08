cmake_minimum_required(VERSION 3.20)
project(quant_opt LANGUAGES CXX)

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

# 4. Examples (will build once examples/benchmark_run.cpp exists)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/examples/benchmark_run.cpp")
    add_executable(run_benchmarks examples/benchmark_run.cpp)
    target_link_libraries(run_benchmarks PRIVATE opt_core)
endif()


