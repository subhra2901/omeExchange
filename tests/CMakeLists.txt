find_package(GTest REQUIRED)

add_executable(ome_tests 
test_main.cpp
test_types.cpp
test_order_book.cpp
test_matching_engine.cpp)
target_link_libraries(ome_tests PRIVATE ome_core GTest::gtest)

add_test(NAME CoreTypeTest  COMMAND ome_tests)
