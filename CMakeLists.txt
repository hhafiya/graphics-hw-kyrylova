cmake_minimum_required(VERSION 3.30)
project(graphics-hw-kyrylova)

set(CMAKE_CXX_STANDARD 20)
add_definitions(-DUNICODE -D_UNICODE)

set(DIRECTXTK_ROOT "${CMAKE_SOURCE_DIR}/external/DirectXTK")

if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(DXTK_ARCH "x64")
else()
    set(DXTK_ARCH "Win32")
endif()

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
set(DXTK_CFG "${CMAKE_BUILD_TYPE}")

set(DXTK_LIB "${DIRECTXTK_ROOT}/Libs/${DXTK_ARCH}/${DXTK_CFG}/DirectXTK.lib")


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
        src/graphics/AdapterReader.cpp
)

target_include_directories(graphics-hw-kyrylova PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/include/graphics
        ${CMAKE_SOURCE_DIR}/include/keyboard
        ${CMAKE_SOURCE_DIR}/include/mouse
        ${CMAKE_SOURCE_DIR}/include/win_init
        ${DIRECTXTK_ROOT}/Includes
)

target_link_libraries(graphics-hw-kyrylova
        d3d11.lib
        dxgi.lib
        dxguid.lib
        d3dcompiler.lib
        "${DXTK_LIB}"
)
