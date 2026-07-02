cmake_minimum_required(VERSION 3.30)
project(graphics-hw-kyrylova)

set(CMAKE_CXX_STANDARD 20)
add_definitions(-DUNICODE -D_UNICODE)

# -------------------------------
# Assimp
# -------------------------------

set(ASSIMP_ROOT "${CMAKE_CURRENT_LIST_DIR}/external/assimp")

add_library(assimp::assimp SHARED IMPORTED
        include/graphics/Light.h
        include/graphics/ImguiManager.h
        include/graphics/SkyBox.h
        include/graphics/Animation.h
)

set_target_properties(assimp::assimp PROPERTIES
        IMPORTED_IMPLIB "${ASSIMP_ROOT}/lib/x64/assimp-vc143-mt.lib"
        IMPORTED_LOCATION "${ASSIMP_ROOT}/bin/x64/assimp-vc143-mt.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${ASSIMP_ROOT}/include"
)
set(DIRECTXTK_ROOT "${CMAKE_SOURCE_DIR}/external/DirectXTK")

if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(DXTK_ARCH "x64")
else()
    set(DXTK_ARCH "Win32")
endif()

# if (NOT CMAKE_BUILD_TYPE)
#     set(CMAKE_BUILD_TYPE Debug)
# endif()
# set(DXTK_CFG "${CMAKE_BUILD_TYPE}")

# set(DXTK_LIB "${DIRECTXTK_ROOT}/Libs/${DXTK_ARCH}/${DXTK_CFG}/DirectXTK.lib")

set(DXTK_LIB "${DIRECTXTK_ROOT}/Libs/${DXTK_ARCH}/$<CONFIG>/DirectXTK.lib")

add_executable(graphics-hw-kyrylova WIN32
        src/Main.cpp
        src/Engine.cpp
        src/win_init/StringHelper.cpp
        src/win_init/ErrorLogger.cpp
        src/win_init/RenderWindow.cpp
        src/keyboard/KeyboardEvent.cpp
        src/keyboard/KeyboardClass.cpp
        src/mouse/MouseClass.cpp
        src/mouse/MouseEvent.cpp
        src/graphics/Graphics.cpp
        src/graphics/AdapterReader.cpp
        src/graphics/Shaders.cpp
        src/graphics/Camera.cpp
        src/graphics/Timer.cpp
        src/graphics/Model.cpp
        src/graphics/Mesh.cpp
        src/graphics/GameObject.cpp
        src/graphics/Transformable.cpp
        src/graphics/Color.cpp
        src/graphics/Texture.cpp
        src/graphics/MeshSystem.cpp
        src/graphics/Light.cpp
        src/graphics/ShadowMap.cpp
        src/graphics/ImguiManager.cpp
        src/graphics/SkyBox.cpp

)

# -------------------------------
# ImGui
# -------------------------------
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/external/ImGui")

file(GLOB IMGUI_SOURCES
        ${IMGUI_DIR}/*.cpp
)
target_sources(graphics-hw-kyrylova PRIVATE ${IMGUI_SOURCES})

target_include_directories(graphics-hw-kyrylova PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/include/graphics
        ${CMAKE_SOURCE_DIR}/include/keyboard
        ${CMAKE_SOURCE_DIR}/include/mouse
        ${CMAKE_SOURCE_DIR}/include/win_init
        ${DIRECTXTK_ROOT}/Includes
        ${IMGUI_DIR}
)

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
)

target_link_libraries(graphics-hw-kyrylova
        d3d11.lib
        dxgi.lib
        dxguid.lib
        d3dcompiler.lib
        "${DXTK_LIB}"
        assimp::assimp
)

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:assimp::assimp>"
        "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>"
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

set(SHADER_VS_SOURCE2 ${CMAKE_SOURCE_DIR}/shaders/VshaderMesh.hlsl)
set(SHADER_VS_OUTPUT2 ${CMAKE_BINARY_DIR}/shaders/shader_vs_mesh.cso)

add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT2}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT2} ${SHADER_VS_SOURCE2}
        DEPENDS ${SHADER_VS_SOURCE2}
        COMMENT "Compiling vertex shader"
)

set(SHADER_VS_SOURCE3 ${CMAKE_SOURCE_DIR}/shaders/VDepthOnlyShader.hlsl)
set(SHADER_VS_OUTPUT3 ${CMAKE_BINARY_DIR}/shaders/shader_vs_depthOnly.cso)

add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT3}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT3} ${SHADER_VS_SOURCE3}
        DEPENDS ${SHADER_VS_SOURCE3}
        COMMENT "Compiling vertex shader"
)

set(SHADER_VS_SOURCE4 ${CMAKE_SOURCE_DIR}/shaders/VDepthOnlyShaderMesh.hlsl)
set(SHADER_VS_OUTPUT4 ${CMAKE_BINARY_DIR}/shaders/shader_vs_depthOnlyMesh.cso)

add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT4}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT4} ${SHADER_VS_SOURCE4}
        DEPENDS ${SHADER_VS_SOURCE4}
        COMMENT "Compiling vertex shader"
)

set(SHADER_VS_SOURCE5 ${CMAKE_SOURCE_DIR}/shaders/VCubeMapShader.hlsl)
set(SHADER_VS_OUTPUT5 ${CMAKE_BINARY_DIR}/shaders/sky_vs.cso)

add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT5}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT5} ${SHADER_VS_SOURCE5}
        DEPENDS ${SHADER_VS_SOURCE5}
        COMMENT "Compiling vertex shader"
)

set(SHADER_VS_SOURCE6 ${CMAKE_SOURCE_DIR}/shaders/shader_vs_fullscreen.hlsl)
set(SHADER_VS_OUTPUT6 ${CMAKE_BINARY_DIR}/shaders/shader_vs_fullscreen.cso)

add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT6}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT6} ${SHADER_VS_SOURCE6}
        DEPENDS ${SHADER_VS_SOURCE6}
        COMMENT "Compiling fullscreen vertex shader for tonemapping"
)

# -------------------------------
# Pixel Shader
# -------------------------------

set(SHADER_PS_SOURCE ${CMAKE_SOURCE_DIR}/shaders/Pshader.hlsl)
set(SHADER_PS_OUTPUT ${CMAKE_BINARY_DIR}/shaders/shader_ps.cso)

add_custom_command(
        OUTPUT ${SHADER_PS_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS_OUTPUT} ${SHADER_PS_SOURCE}
        DEPENDS ${SHADER_PS_SOURCE}
        COMMENT "Compiling pixel shader"
)

set(SHADER_PS2_SOURCE ${CMAKE_SOURCE_DIR}/shaders/Pshader_noLight.hlsl)
set(SHADER_PS2_OUTPUT ${CMAKE_BINARY_DIR}/shaders/shader_ps_no_light.cso)

add_custom_command(
        OUTPUT ${SHADER_PS2_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS2_OUTPUT} ${SHADER_PS2_SOURCE}
        DEPENDS ${SHADER_PS2_SOURCE}
        COMMENT "Compiling pixel shader"
)

set(SHADER_PS3_SOURCE ${CMAKE_SOURCE_DIR}/shaders/PCubeMapShader.hlsl)
set(SHADER_PS3_OUTPUT ${CMAKE_BINARY_DIR}/shaders/sky_ps.cso)

add_custom_command(
        OUTPUT ${SHADER_PS3_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS3_OUTPUT} ${SHADER_PS3_SOURCE}
        DEPENDS ${SHADER_PS3_SOURCE}
        COMMENT "Compiling pixel shader"
)

set(SHADER_PS4_SOURCE ${CMAKE_SOURCE_DIR}/shaders/shader_ps_tonemap.hlsl)
set(SHADER_PS4_OUTPUT ${CMAKE_BINARY_DIR}/shaders/shader_ps_tonemap.cso)

add_custom_command(
        OUTPUT ${SHADER_PS4_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS4_OUTPUT} ${SHADER_PS4_SOURCE}
        DEPENDS ${SHADER_PS4_SOURCE}
        COMMENT "Compiling tonemapping pixel shader"
)

add_custom_target(compile_shaders ALL DEPENDS
        ${SHADER_VS_OUTPUT} ${SHADER_VS_OUTPUT2} ${SHADER_VS_OUTPUT3} ${SHADER_VS_OUTPUT4} ${SHADER_VS_OUTPUT5} ${SHADER_VS_OUTPUT6}
        ${SHADER_PS_OUTPUT} ${SHADER_PS2_OUTPUT} ${SHADER_PS3_OUTPUT} ${SHADER_PS4_OUTPUT}
)

add_dependencies(graphics-hw-kyrylova compile_shaders)

add_custom_command(TARGET graphics-hw-kyrylova POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT2} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT3} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT4} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT5} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_VS_OUTPUT6} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_PS_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_PS2_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_PS3_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_PS4_OUTPUT} $<TARGET_FILE_DIR:graphics-hw-kyrylova>/shaders
)