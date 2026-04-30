find_package(benchmark REQUIRED)

add_executable(bench_insert bench_insert.cpp)
target_link_libraries(bench_insert PRIVATE tsdb_static benchmark::benchmark)

add_executable(bench_query bench_query.cpp)
target_link_libraries(bench_query PRIVATE tsdb_static benchmark::benchmark)
