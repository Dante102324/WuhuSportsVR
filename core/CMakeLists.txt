cmake_minimum_required(VERSION 3.20)
project(wuhu_core VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(wuhu_core STATIC
    src/input/wiimote_state.cpp
    src/input/wiimote_report.cpp
    src/input/quest_mapping.cpp
    src/vr/comfort.cpp
    src/net/codec.cpp
)
target_include_directories(wuhu_core PUBLIC include)
if(MSVC)
    target_compile_options(wuhu_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(wuhu_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(wuhu_core_tests
    tests/test_main.cpp
    tests/core_tests.cpp
)
target_link_libraries(wuhu_core_tests PRIVATE wuhu_core)
if(MSVC)
    target_compile_options(wuhu_core_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(wuhu_core_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME wuhu_core_tests COMMAND wuhu_core_tests)
