cmake_minimum_required(VERSION 3.30)
project(graphics-hw-kyrylova)

set(CMAKE_CXX_STANDARD 20)
add_definitions(-DUNICODE -D_UNICODE)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(graphics-hw-kyrylova WIN32
        src/Main.cpp
        include/StringConverter.h
        src/StringConverter.cpp
        include/ErrorLogger.h
        src/ErrorLogger.cpp
        include/RenderWindow.h
        src/RenderWindow.cpp
        include/Engine.h
        src/Engine.cpp
        include/keyboard/KeyboardEvent.h
        src/keyboard/KeyboardEvent.cpp
        include/keyboard/KeyboardClass.h
        src/keyboard/KeyboardClass.cpp
        include/mouse/MouseClass.h
        src/mouse/MouseClass.cpp
        include/mouse/MouseEvent.h
        src/mouse/MouseEvent.cpp
)
