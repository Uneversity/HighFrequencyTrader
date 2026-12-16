cmake_minimum_required(VERSION 3.14)
project(orderbook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(orderbook src/orderbook.cpp)
target_include_directories(orderbook PUBLIC include)

add_executable(orderbook_demo src/main.cpp)
target_link_libraries(orderbook_demo  orderbook)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(orderbook_test tests/orderbook_test.cpp tests/matching_test.cpp)
target_link_libraries(orderbook_test orderbook GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(orderbook_test)