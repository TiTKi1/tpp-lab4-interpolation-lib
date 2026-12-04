cmake_minimum_required(VERSION 3.21)

project(ShortestPathsLab7 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Вихідні файли містять українські рядки в UTF-8.
    add_compile_options(/utf-8 /W4)
endif()

# Статична бібліотека (варіант 10 «Найкоротші шляхи»): клас WeightedGraph,
# алгоритми Дейкстри/Флойда–Воршелла, ієрархія винятків, ScopeLogger.
add_library(ShortestPathsLib STATIC
    src/GraphExceptions.cpp
    src/WeightedGraph.cpp
    src/ShortestPaths.cpp
    src/ScopeLogger.cpp
)
target_include_directories(ShortestPathsLib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Демонстраційна програма: обробка помилок, throw;, strong-гарантія,
# розкручування стека.
add_executable(ShortestPathsDemo demo/main.cpp)
target_link_libraries(ShortestPathsDemo PRIVATE ShortestPathsLib)

# Демонстрація некоректного генерування винятків (int, std::string).
add_executable(BadExceptionTypesDemo bad_practice_demo/BadExceptionTypesDemo.cpp)

# Модульні тести Google Test (залежність підключається через vcpkg).
find_package(GTest CONFIG REQUIRED)

enable_testing()

add_executable(ShortestPathsTests tests/ShortestPathsTests.cpp)
target_link_libraries(ShortestPathsTests PRIVATE ShortestPathsLib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ShortestPathsTests)
