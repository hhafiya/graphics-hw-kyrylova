## Homework 3

### Author: Iryna Kyrylova
#### API: DirectX11
#### Late days used: 0 this lab, 1 overall
- IDE: CLion
- Build system: CMake(Shader compilation happens as part of the CMake build process)
- Toolchain: Visual Studio

Used a YouTube tutorial to understand DirectX 11 initialization and rendering pipeline.<br>Reference: https://www.youtube.com/playlist?list=PLcacUGyBsOIBlGyQQWzp6D1Xn6ZENx9Y2


### Additional tasks

#### Lab 3 Lightning:

Added the ability to move lamps dynamically.  
You can control the lamps using the camera and select which lamp to move.

### Controls
- Press **C** and move the camera to move the currently selected lamp.
- Select a lamp by pressing one of the number keys:
    - **1** – Spot Light
    - **2** – Directional Light
    - **3** – Point Light

- Implemented a Light class to handle three types of lighting: point, directional, and spot.
- Wrote a pixel shader that supports ambient, point, directional, and spot lighting calculations.
- Added specular highlights using the Blinn-Phong reflection, possible to turn off.
- Light color, intensity, and specular power can be changed.

![PCF_Comparison.png](ScreenShots/PCF_Comparison.png)\
![NoPCF_Comparison](ScreenShots/NoPCF_Comparison.png)
![PCF_NoComparison.png](ScreenShots/PCF_NoComparison.png)
![![NoPCF_NoComparison.png](ScreenShots/NoPCF_NoComparison.png)
