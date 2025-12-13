## Homework 5

### Author: Iryna Kyrylova
#### API: DirectX11
#### Late days used: 1 this lab, 4 overall
- IDE: CLion
- Build system: CMake(Shader compilation happens as part of the CMake build process)
- Toolchain: Visual Studio

#### Lab 5 PBR and HDR:

You can move lamps with:

### Controls
- Select a lamp:
  - Press the corresponding number key to choose a lamp type:
    - **1** – Spot Light
    - **2** – Directional Light
    - **3** – Point Light
- Move the selected lamp:
  - Press and hold C and move the camera – the currently selected lamp will follow.

- You can also move faster if press and hold Q while moving.

### HDR tonemapping

This lab I implemented HDR tonemapping as a full screen pass. I have 2 of them:
- Reinhard
- ACES Filmic

**Reinhard** uses only pixel intensity and simple rational function. Since the main idea is "big numbers -> small numbers"
this tonemapping method cause disaturation, colors on the images are not bright enough.

**ACES Filmic** is an approximation of ACES RRT + ODT, that models how people see light + how display shows it.
Uses filmic curve. Preserves highlight color and keeps contrast in midtones.

Here are the images for comparison:

| RAW HDR                                                              | ACES | Reinhard|
|----------------------------------------------------------------------|------|----------|
| ![RAW1.png](ScreenShots/RAW1.png)  |  ![ACES1.png](ScreenShots/ACES1.png) |![Reinhard1.png](ScreenShots/Reinhard1.png)|
| ![RAW2.png](ScreenShots/RAW2.png) | ![ACES2.png](ScreenShots/ACES2.png) |![Reinhard2.png](ScreenShots/Reinhard2.png)|

### PBR
Also here is an example of PBR and Normal Mapping:

![PBR.png](ScreenShots/PBR.png)

### Animations
|                                                               | ||
|----------------------------------------------------------------------|------|----------|
| ![Anim1.gif](ScreenShots/Anim1.gif)  |  ![Anim2.gif](ScreenShots/Anim2.gif) |![Anim3.gif](ScreenShots/Anim3.gif)|