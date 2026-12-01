cmake_minimum_required(VERSION 3.10.0)
project(Crystallize VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(Crystallize
    src/main.cpp
    src/glad.c
    src/patterns.cpp
)
target_compile_definitions(Crystallize PRIVATE PATTERN_DIR="${CMAKE_SOURCE_DIR}/patterns")
target_include_directories(Crystallize PRIVATE include)
target_link_libraries(Crystallize PRIVATE glfw OpenGL::GL)