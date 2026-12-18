cmake_minimum_required(VERSION 3.16)
project(EinsteinChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(einstein_core
    src/core/board.cpp
    src/core/layout.cpp
    src/core/random.cpp
    src/core/rules.cpp
    src/core/state.cpp
)
target_include_directories(einstein_core PUBLIC src)

add_library(einstein_game src/game/game.cpp)
target_link_libraries(einstein_game PUBLIC einstein_core)

add_executable(einstein-cli apps/cli/main.cpp apps/cli/cli.cpp)
target_link_libraries(einstein-cli PRIVATE einstein_game)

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

    add_executable(test_game tests/test_game.cpp)
    target_link_libraries(test_game PRIVATE einstein_game)
    add_test(NAME game COMMAND test_game)

    add_executable(test_cli tests/test_cli.cpp apps/cli/cli.cpp)
    target_include_directories(test_cli PRIVATE apps/cli)
    target_link_libraries(test_cli PRIVATE einstein_game)
    add_test(NAME cli COMMAND test_cli)
endif()
