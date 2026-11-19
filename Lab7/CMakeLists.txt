cmake_minimum_required(VERSION 3.21)

project(InterpolationTaskLab7 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Модернізована бібліотека (Варіант 3: Інтерполяція) з класом
# InterpolationTask, ієрархією винятків та RAII-класом ScopeLogger.
add_library(InterpolationTaskLib STATIC
    src/InterpolationTask.cpp
    src/InterpolationExceptions.cpp
    src/ScopeLogger.cpp
)

target_include_directories(InterpolationTaskLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(InterpolationTaskLib PUBLIC cxx_std_20)

# Демонстраційна програма, яка використовує бібліотеку та показує
# обробку помилкових ситуацій, ланцюжок поширення винятків,
# розкручування стека та strong-гарантію безпеки.
add_executable(InterpolationDemo src/main.cpp)
target_link_libraries(InterpolationDemo PRIVATE InterpolationTaskLib)

# Окремий файл, що демонструє некоректний підхід до генерування
# винятків примітивних типів (int, std::string).
add_executable(BadExceptionTypesDemo bad_practice_demo/BadExceptionTypesDemo.cpp)
target_compile_features(BadExceptionTypesDemo PRIVATE cxx_std_20)

# Модульні тести Google Test.
find_package(GTest CONFIG REQUIRED)

add_executable(InterpolationTaskTests tests/InterpolationTaskTests.cpp)
target_link_libraries(InterpolationTaskTests PRIVATE
    InterpolationTaskLib
    GTest::gtest
    GTest::gtest_main
)

enable_testing()
include(GoogleTest)
gtest_discover_tests(InterpolationTaskTests)
