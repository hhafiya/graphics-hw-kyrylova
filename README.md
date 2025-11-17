## Homework 4

### Author: Iryna Kyrylova
#### API: DirectX11
#### Late days used: 2 this lab, 3 overall
- IDE: CLion
- Build system: CMake(Shader compilation happens as part of the CMake build process)
- Toolchain: Visual Studio

### Additional tasks
SkyBox from HW2
![CubeMap.png](ScreenShots/CubeMap.png)<br>

#### Lab 4 Shadows and Blending:

I kept the ability to move lamps, as it helps when positioning the directional light for shadows.

### Controls
- Select a lamp:
  - Press the corresponding number key to choose a lamp type:
    - **1** – Spot Light
    - **2** – Directional Light
    - **3** – Point Light
- Move the selected lamp:
  - Press and hold C and move the camera – the currently selected lamp will follow.

- You can also move faster if press and hold Q while moving.


- Made ShadowMap class which is responsible for setting up all resources needed for shadow rendering,
such as depth texture, depth-stencil view, shader resource view, and sampler states. Needed to correctly render depth only path
from a light’s perspective.
- MeshSystem now has another method to render depth only path.
- Added method to light class to get light view projection matrix.
- Made new constant buffer with values needed for shadows and updated pixel shader.
- Added blending and implemented painter algorithm. Only non instanced objects can be rendered correctly now.
- Added ImGui: bias can be changed, and you can choose the sampler to see the difference.

| No PCF and No Comparison                                           | Only Comparison | Only PCF |
|---------------------------------------------------------------|----------------|----------|
| ![NoPCF_NoComparison.png](ScreenShots/NoPCF_NoComparison.png) | ![NoPCF_Comparison.png](ScreenShots/NoPCF_Comparison.png) | ![PCF_NoComparison.png](ScreenShots/PCF_NoComparison.png) |

| PCF and Comparison  |
|--------------------------|
| ![PCF_Comparison.png](ScreenShots/PCF_Comparison.png) |
Blending result:
![blending.png](ScreenShots/blending.png)
