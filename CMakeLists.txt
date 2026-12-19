cmake_minimum_required(VERSION 3.16)
project(smart_plant_monitoring LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(FW_DIR "${CMAKE_CURRENT_SOURCE_DIR}/smart_plant_monitor")

add_library(plant_logic STATIC
    ${FW_DIR}/sensor_processing.cpp
    ${FW_DIR}/irrigation_logic.cpp
    ${FW_DIR}/display_formatter.cpp
)

target_include_directories(plant_logic PUBLIC ${FW_DIR})

if(MSVC)
    target_compile_options(plant_logic PRIVATE /W4 /WX)
else()
    target_compile_options(plant_logic PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()
add_executable(test_plant_logic tests/test_plant_logic.cpp)
target_link_libraries(test_plant_logic PRIVATE plant_logic)
add_test(NAME plant_logic_tests COMMAND test_plant_logic)
