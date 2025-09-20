cmake_minimum_required(VERSION 3.30)
project(graphics-hw-kyrylova)

set(CMAKE_CXX_STANDARD 20)
add_definitions(-DUNICODE -D_UNICODE)

include_directories(${CMAKE_SOURCE_DIR}/external/directxtk/Inc)

file(GLOB DIRECTXTk_SOURCES
        ${CMAKE_SOURCE_DIR}/external/directxtk/Src/*.cpp
)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(graphics-hw-kyrylova WIN32
        src/Main.cpp
        src/win_init/StringConverter.cpp
        src/win_init/ErrorLogger.cpp
        src/win_init/RenderWindow.cpp
        src/Engine.cpp
        src/keyboard/KeyboardEvent.cpp
        src/keyboard/KeyboardClass.cpp
        src/mouse/MouseClass.cpp
        src/mouse/MouseEvent.cpp
        src/graphics/Graphics.cpp
        include/graphics/Graphics.h
        include/Engine.h
        src/graphics/AdapterReader.cpp
        include/graphics/AdapterReader.h
)

target_link_libraries(graphics-hw-kyrylova
        d3d11
        dxgi
        dxguid
        d3dcompiler
)
