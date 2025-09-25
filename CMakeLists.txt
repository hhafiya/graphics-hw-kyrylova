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
        src/graphics/Shaders.cpp
        src/graphics/Camera.cpp
        src/graphics/Timer.cpp
        include/graphics/Model.h
        src/graphics/Model.cpp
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

# -------------------------------
# Vertex Shader
# -------------------------------
set(SHADER_VS_SOURCE ${CMAKE_SOURCE_DIR}/shaders/Vshader.hlsl)
set(SHADER_VS_OUTPUT ${CMAKE_BINARY_DIR}/shaders/shader_vs.cso)

add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT} ${SHADER_VS_SOURCE}
        DEPENDS ${SHADER_VS_SOURCE}
        COMMENT "Compiling vertex shader"
)

# -------------------------------
# Pixel Shader
# -------------------------------

#set(SHADER_PS_SOURCE ${CMAKE_SOURCE_DIR}/shaders/Pshader.hlsl)
#set(SHADER_PS_OUTPUT ${CMAKE_BINARY_DIR}/shaders/shader_ps.cso)
#add_custom_command(
#        OUTPUT ${SHADER_PS_OUTPUT}
#        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS_OUTPUT} ${SHADER_PS_SOURCE}
#        DEPENDS ${SHADER_PS_SOURCE}
#        COMMENT "Compiling pixel shader"
# )
#
#add_custom_target(compile_shaders ALL DEPENDS ${SHADER_VS_OUTPUT} ${SHADER_PS_OUTPUT})
#
#add_dependencies(graphics-hw-kyrylova compile_shaders)
#
#add_custom_command(TARGET graphics-hw-kyrylova POST_BUILD
#        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
#        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
#        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_PS_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
#)

set(SHADER_PS1_SOURCE ${CMAKE_SOURCE_DIR}/shaders/Pshader1.hlsl)
set(SHADER_PS1_OUTPUT ${CMAKE_BINARY_DIR}/shaders/shader_ps1.cso)

add_custom_command(
        OUTPUT ${SHADER_PS1_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS1_OUTPUT} ${SHADER_PS1_SOURCE}
        DEPENDS ${SHADER_PS1_SOURCE}
        COMMENT "Compiling pixel shader 1"
)

set(SHADER_PS2_SOURCE ${CMAKE_SOURCE_DIR}/shaders/Pshader2.hlsl)
set(SHADER_PS2_OUTPUT ${CMAKE_BINARY_DIR}/shaders/shader_ps2.cso)

add_custom_command(
        OUTPUT ${SHADER_PS2_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS2_OUTPUT} ${SHADER_PS2_SOURCE}
        DEPENDS ${SHADER_PS2_SOURCE}
        COMMENT "Compiling pixel shader 2"
)

add_custom_target(compile_shaders ALL DEPENDS
        ${SHADER_VS_OUTPUT} ${SHADER_PS1_OUTPUT} ${SHADER_PS2_OUTPUT}
)

add_dependencies(graphics-hw-kyrylova compile_shaders)

add_custom_command(TARGET graphics-hw-kyrylova POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_PS1_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_PS2_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
)
