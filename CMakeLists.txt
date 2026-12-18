cmake_minimum_required(VERSION 3.16)
project(EinsteinChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(einstein-cli apps/cli/main.cpp)

add_library(einstein_core
    src/core/board.cpp
    src/core/layout.cpp
    src/core/random.cpp
    src/core/rules.cpp
)
target_include_directories(einstein_core PUBLIC src)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_board tests/test_board.cpp)
    target_link_libraries(test_board PRIVATE einstein_core)
    add_test(NAME board COMMAND test_board)

    add_executable(test_rules tests/test_rules.cpp)
    target_link_libraries(test_rules PRIVATE einstein_core)
    add_test(NAME rules COMMAND test_rules)

    add_executable(test_layout tests/test_layout.cpp)
    target_link_libraries(test_layout PRIVATE einstein_core)
    add_test(NAME layout COMMAND test_layout)
endif()
