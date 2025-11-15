## Homework 4

### Author: Iryna Kyrylova
#### API: DirectX11
#### Late days used: 2 this lab, 3 overall
- IDE: CLion
- Build system: CMake(Shader compilation happens as part of the CMake build process)
- Toolchain: Visual Studio

### Additional tasks

#### Lab 4 Shadows and Blending:

I kept the ability to move lamps, as it helps when positioning the directional light for shadows.

### Controls
- Select a lamp:
  - Press and hold the corresponding number key to choose a lamp type:
    - **1** – Spot Light
    - **2** – Directional Light
    - **3** – Point Light
- Move the selected lamp:
  - Press C and move the camera – the currently selected lamp will follow.


- Made ShadowMap class which is responsible for setting up all resources needed for shadow rendering,
such as depth texture, depth-stencil view, shader resource view, and sampler states. Needed to correctly render depth only path
from a light’s perspective.
- MeshSystem now has another method to render depth only path.
- Added method to light class to get light view projection matrix.
- Made new constant buffer with values needed for shadows and updated pixel shader.
- Added blending and implemented painter algorithm. Only non instanced objects can be rendered correctly now.
- Added ImGui: bias can be changed, and you can choose the sampler to see the difference.

PCF and Comparison
![PCF_Comparison.png](ScreenShots/PCF_Comparison.png)<br>

Only Comparison
![NoPCF_Comparison](ScreenShots/NoPCF_Comparison.png)<br>

Only PCF
![PCF_NoComparison.png](ScreenShots/PCF_NoComparison.png)<br>

No PCF and No Comparison
![NoPCF_NoComparison.png](ScreenShots/NoPCF_NoComparison.png)<br>

Blending result:
![blending.png](ScreenShots/blending.png)
