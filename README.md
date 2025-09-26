## Homework 1

### Author: Iryna Kyrylova
#### API: DirectX11
#### Late days used: 0
- IDE: CLion
- Build system: CMake(Shader compilation happens as part of the CMake build process)
- Toolchain: Visual Studio

Used a YouTube tutorial to understand DirectX 11 initialization and rendering pipeline.<br>Reference: https://www.youtube.com/playlist?list=PLcacUGyBsOIBlGyQQWzp6D1Xn6ZENx9Y2

### Added to engine: 

- RenderWindow - creates and manages the application empty window
- Keyboard class detects key presses and releases
- Mouse class tracks mouse movement, its button states, and gives mouse relative movement data
- Swap chain is initialized of course
- The GPU adapter with the largest amount of dedicated video memory is selected automatically
- Depth-stencil buffer initialized for proper 3D object rendering
- Initialized vertex shader and two pixel shaders for rendering a cube with two colors, defined input layout
- Used index buffer to reuse vertices
- Rasterizer state to control culling and fill mode
- Camera class sets projection matrix and updates view matrix , delta time used for frame independent movement
- You can rotate the camera using right mouse button, but there is 90° up/down restriction to prevent flipping over
- WASD to move around
- LShift - move along down vector and space - up vector
---
### Additional tasks:

- Сreated a Model class to allow changing the world matrix, so the cube can move or rotate. Those moves are frame
independent the same way as in the Camera class.