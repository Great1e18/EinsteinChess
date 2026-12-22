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

add_library(einstein_ai
    src/ai/factory.cpp
    src/ai/evaluation/evaluator.cpp
    src/ai/evaluation/linear.cpp
    src/ai/features/pieces.cpp
    src/ai/evaluation/mlp/models.cpp
    src/ai/evaluation/mlp/hybrid.cpp
    src/ai/evaluation/material_distance.cpp
    src/ai/search/greedy.cpp
    src/ai/search/expectiminimax.cpp
    src/ai/search/monte_carlo.cpp
    src/ai/search/mcts.cpp
    src/ai/search/rollout.cpp
    src/ai/strategies/expectiminimax_strategy.cpp
    src/ai/strategies/monte_carlo_strategy.cpp
    src/ai/strategies/rule_strategy.cpp
    src/ai/strategies/greedy_strategy.cpp
    src/ai/strategies/random_strategy.cpp
)
target_link_libraries(einstein_ai PUBLIC einstein_core)

add_library(einstein_game src/game/game.cpp)
target_link_libraries(einstein_game PUBLIC einstein_core)

add_library(einstein_cli apps/cli/cli.cpp apps/cli/coordinates.cpp)
target_include_directories(einstein_cli PUBLIC apps/cli)
target_link_libraries(einstein_cli PUBLIC einstein_core PRIVATE einstein_game einstein_ai)

add_executable(einstein-cli apps/cli/main.cpp)
target_link_libraries(einstein-cli PRIVATE einstein_cli)

add_library(einstein_arena src/arena/match.cpp src/arena/arena.cpp)
target_link_libraries(einstein_arena PUBLIC einstein_game einstein_ai)

add_executable(einstein-arena apps/arena/main.cpp)
target_link_libraries(einstein-arena PRIVATE einstein_arena)

include(CTest)
if(BUILD_TESTING)
    function(add_einstein_test name library)
        add_executable(test_${name} tests/test_${name}.cpp)
        target_link_libraries(test_${name} PRIVATE ${library})
        add_test(NAME ${name} COMMAND test_${name})
    endfunction()

    add_einstein_test(board einstein_core)
    add_einstein_test(rules einstein_core)
    add_einstein_test(layout einstein_core)
    add_einstein_test(random einstein_core)
    add_einstein_test(random_strategy einstein_ai)
    add_einstein_test(greedy_strategy einstein_ai)
    add_einstein_test(search einstein_ai)
    add_einstein_test(mcts einstein_ai)
    add_einstein_test(game einstein_game)
    add_einstein_test(arena einstein_arena)
    add_einstein_test(cli einstein_cli)
endif()

add_executable(einstein-benchmark apps/benchmark/main.cpp)
target_link_libraries(einstein-benchmark PRIVATE einstein_ai)

add_executable(einstein-positions apps/positions/main.cpp)
target_link_libraries(einstein-positions PRIVATE einstein_core)

option(EINSTEIN_BOTZONE "Build the JsonCpp Botzone adapter" OFF)
if(EINSTEIN_BOTZONE)
    find_package(jsoncpp CONFIG REQUIRED)
    add_executable(einstein-botzone apps/botzone/main.cpp src/botzone/protocol.cpp)
    target_link_libraries(einstein-botzone PRIVATE einstein_ai JsonCpp::JsonCpp)
    if(BUILD_TESTING)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        add_test(NAME botzone COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_botzone.py $<TARGET_FILE:einstein-botzone>)
    endif()
endif()

add_executable(einstein-dataset apps/dataset/main.cpp)
target_link_libraries(einstein-dataset PRIVATE einstein_game einstein_ai)
