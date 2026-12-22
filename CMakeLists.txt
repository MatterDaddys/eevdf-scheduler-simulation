cmake_minimum_required(VERSION 3.16)
project(eevdf_scheduler_simulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Kernlogik als Bibliothek, damit Programm und Tests denselben Code nutzen
add_library(eevdf_core STATIC
    src/Process.cpp
    src/EevdfScheduler.cpp
    src/CfsScheduler.cpp
    src/Simulator.cpp
)
target_include_directories(eevdf_core PUBLIC include)
target_compile_options(eevdf_core PRIVATE -Wall -Wextra -Wpedantic)

# Programm: ./build/eevdf-sim scenarios/beispiel.csv
add_executable(eevdf-sim src/main.cpp)
target_link_libraries(eevdf-sim PRIVATE eevdf_core)

# Tests: ctest --test-dir build
enable_testing()
add_executable(eevdf-tests tests/test_eevdf.cpp)
target_link_libraries(eevdf-tests PRIVATE eevdf_core)
add_test(NAME eevdf-tests COMMAND eevdf-tests)
