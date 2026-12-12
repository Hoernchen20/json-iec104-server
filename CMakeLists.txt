cmake_minimum_required(VERSION 3.18...3.31)

project(json-iec104-server LANGUAGES C)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

# Extract downloaded archives with the current time as timestamp (CMP0135).
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)

# --- Dependencies ------------------------------------------------------------
# Pinned to release tarballs and verified by hash. To build offline or against
# a local checkout, pass e.g. -DFETCHCONTENT_SOURCE_DIR_LIB60870=/path/to/lib60870

FetchContent_Declare(lib60870
    URL      https://github.com/mz-automation/lib60870/archive/refs/tags/v2.4.1.tar.gz
    URL_HASH SHA256=d5708b9885c2c068ac9d9bae4696a624bd1d1d6645a1b1a9261c00274bc36c3a
    SOURCE_SUBDIR lib60870-C
)

# cJSON is a single source file; compile it directly instead of using its
# CMake project (which adds shared libs, tests and install rules).
# SOURCE_SUBDIR points to a directory without a CMakeLists.txt, so
# FetchContent only downloads the sources.
FetchContent_Declare(cjson
    URL      https://github.com/DaveGamble/cJSON/archive/refs/tags/v1.7.19.tar.gz
    URL_HASH SHA256=7fa616e3046edfa7a28a32d5f9eacfd23f92900fe1f8ccd988c1662f30454562
    SOURCE_SUBDIR do-not-add-subdirectory
)

# Only build the static library from lib60870.
set(BUILD_EXAMPLES OFF)
set(BUILD_TESTS OFF)

FetchContent_MakeAvailable(lib60870 cjson)

set_target_properties(lib60870-shared PROPERTIES EXCLUDE_FROM_ALL ON)

# lib60870 does not export its include directories, so attach them here.
set(LIB60870_DIR ${lib60870_SOURCE_DIR}/lib60870-C)
target_include_directories(lib60870 INTERFACE
    ${LIB60870_DIR}/src/inc/api
    ${LIB60870_DIR}/src/hal/inc
    ${LIB60870_DIR}/src/common/inc
)

add_library(cjson STATIC ${cjson_SOURCE_DIR}/cJSON.c)
target_include_directories(cjson PUBLIC ${cjson_SOURCE_DIR})

find_package(Threads REQUIRED)

# --- Application -------------------------------------------------------------

if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/server_config.h)
    message(FATAL_ERROR
        "server_config.h not found. Copy server_config.h.example to "
        "server_config.h and adjust it to your setup.")
endif()

add_executable(json-iec104-server json-iec104-server.c convert.c)
target_compile_options(json-iec104-server PRIVATE -Wall -Wundef -Werror -pedantic)
target_link_libraries(json-iec104-server PRIVATE lib60870 cjson Threads::Threads)
