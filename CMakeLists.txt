cmake_minimum_required(VERSION 3.30)
project(firsttriangle)

set(CMAKE_CXX_STANDARD 20)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(firsttriangle WIN32
        ../../Desktop/Graphics/graphics-hw-kyrylova/src/Main.cpp
        ../../Desktop/Graphics/graphics-hw-kyrylova/src/Graphics.cpp
)
