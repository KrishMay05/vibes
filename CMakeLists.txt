cmake_minimum_required(VERSION 3.20)
project(tsdb VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(TSDB_SOURCES
    src/schema.cpp
    src/db.cpp
    src/storage/series.cpp
    src/memory/lru.cpp
    src/query/range_query.cpp
    src/ttl/retention.cpp
)

# ---- Libraries ----

add_library(tsdb_static STATIC ${TSDB_SOURCES})
target_include_directories(tsdb_static
    PUBLIC  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PRIVATE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_options(tsdb_static PRIVATE -Wall -Wextra -O2)

add_library(tsdb_shared SHARED ${TSDB_SOURCES})
target_include_directories(tsdb_shared
    PUBLIC  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PRIVATE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_options(tsdb_shared PRIVATE -Wall -Wextra -O2)

# ---- Tests ----

enable_testing()
add_subdirectory(tests)

# ---- Benchmarks (opt-in) ----

option(TSDB_BUILD_BENCHMARKS "Build Google Benchmark targets" OFF)
if(TSDB_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()
