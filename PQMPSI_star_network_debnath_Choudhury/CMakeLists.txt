cmake_minimum_required(VERSION 3.16)
project(pqmpsi_star_network_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(pqmpsi
    src/protocol/bloom_filter.cpp
    src/protocol/pq_mpsi.cpp
)
target_include_directories(pqmpsi PUBLIC include)

if(MSVC)
    target_compile_options(pqmpsi PRIVATE /W4 /permissive-)
else()
    target_compile_options(pqmpsi PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(pqmpsi_benchmark src/main.cpp)
target_link_libraries(pqmpsi_benchmark PRIVATE pqmpsi)

include(CTest)
if(BUILD_TESTING)
    add_executable(pqmpsi_tests tests/test_protocol.cpp)
    target_link_libraries(pqmpsi_tests PRIVATE pqmpsi)
    add_test(NAME pqmpsi_tests COMMAND pqmpsi_tests)
endif()
