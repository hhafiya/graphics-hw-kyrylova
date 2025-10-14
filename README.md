## Homework 3

### Author: Iryna Kyrylova
#### API: DirectX11
#### Late days used: 1 this lab, 1 overall
- IDE: CLion
- Build system: CMake(Shader compilation happens as part of the CMake build process)
- Toolchain: Visual Studio

Used a YouTube tutorial to understand DirectX 11 initialization and rendering pipeline.<br>Reference: https://www.youtube.com/playlist?list=PLcacUGyBsOIBlGyQQWzp6D1Xn6ZENx9Y2


### Additional tasks

Lab 2 - Additional task 1: 

Mesh System to support instanced rendering for arbitrary imported 3D model.

In MeshSystem.cpp I used optimal batching, grouping instances that share the same shaders, textures, and vertex/index buffers into a single batch.
Single DrawIndexedInstanced call is used for them. Also, there is a function that places instances in a grid and automatically updates instance buffers.
Later I am going to add the ability to move instances the same way as GameObjects do. For now, it is only possible to set position and
scaling via AddInstancesGrid.

#### Lab 2:
- Added assimp to the project, no additional setup or compilation required.
- Loaded textured model, found on https://sketchfab.com/
- Instanced rendering both for simple models and imported 3D model with multiple meshes.
- I made a ground plane, which is loaded from ground.obj with a tiled texture applied via UV coordinates.
- Here are the results of step 5:
![Graph 1](graphs/1.png)
![Graph 2](graphs/2.png)

So, instancing does work really well using only one draw call for several models as you can see on the images.
As the number of cubes gets bigger, the performance difference becomes more noticeable. 
With instancing the frame time stays low for thousands of cubes, and rendering each cube
without instancing is pretty slow, and it is even > 16,6 ms all the time.