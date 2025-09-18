cmake_minimum_required(VERSION 3.30)
project(graphics-hw-kyrylova)

set(CMAKE_CXX_STANDARD 20)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(graphics-hw-kyrylova WIN32
        src/Main.cpp
        src/Graphics.cpp
        src/Pipeline.cpp
)
