cmake_minimum_required(VERSION 3.16)

project(lidar_processor
    VERSION 0.2.0
    LANGUAGES CXX
)

# Единые требования к стандарту языка C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 1. Библиотека ядра (парсер LAS, независимый от консоли и UI)
add_library(lidar_core STATIC
    src/las_parser.cpp
)

target_include_directories(lidar_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 2. Консольное приложение (точка входа main.cpp)
add_executable(lidar_processor
    src/main.cpp
)

target_link_libraries(lidar_processor
    PRIVATE
        lidar_core
)

# 3. Строгие предупреждения компилятора для обеих целей
if(MSVC)
    target_compile_options(lidar_core PRIVATE /W4)
    target_compile_options(lidar_processor PRIVATE /W4)
else()
    target_compile_options(lidar_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(lidar_processor PRIVATE -Wall -Wextra -Wpedantic)
endif()