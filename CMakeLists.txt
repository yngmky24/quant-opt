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
# Automatically find and build every .cpp file inside src/examples/
file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS "src/examples/*.cpp")
foreach(EXAMPLE_PATH ${EXAMPLE_SOURCES})
    get_filename_component(EXAMPLE_NAME ${EXAMPLE_PATH} NAME_WE)
    add_executable(${EXAMPLE_NAME} ${EXAMPLE_PATH})
    target_link_libraries(${EXAMPLE_NAME} PRIVATE opt_core)
endforeach()
