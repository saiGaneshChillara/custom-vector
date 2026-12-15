cmake_minimum_required(VERSION 3.20)
project(custom_vector VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Header-only library target
add_library(custom_vector INTERFACE)
target_include_directories(custom_vector INTERFACE include)

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(vector_tests tests/vector_test.cpp)
target_link_libraries(vector_tests PRIVATE custom_vector GTest::gtest_main)

# Strict warnings + Sanitizers in Debug mode
target_compile_options(vector_tests PRIVATE
  -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow
  $<$<CONFIG:Debug>:-fsanitize=address,undefined -fno-omit-frame-pointer>
)
target_link_options(vector_tests PRIVATE
  $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

include(GoogleTest)
gtest_discover_tests(vector_tests)