find_package(GTest REQUIRED)

add_executable(tsdb_tests
    test_schema.cpp
    test_series.cpp
    test_iterator.cpp
    test_db.cpp
)

target_link_libraries(tsdb_tests
    PRIVATE
        tsdb_static
        GTest::gtest
        GTest::gtest_main
)

target_include_directories(tsdb_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

include(GoogleTest)
gtest_discover_tests(tsdb_tests)
