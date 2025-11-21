#ifndef IMGUIMANAGER_H
#define IMGUIMANAGER_H

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>

class ShadowMap;

class ImGuiManager {
public:
    ~ImGuiManager();

    bool Initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* deviceContext);
    void Render(ShadowMap& shadowMap, float& shadowBias,
            float& exposure, float& gamma, int& tonemapMode, bool& enableHDR);
    void Shutdown();

private:
    void RenderShadowWindow(ShadowMap& shadowMap, float& shadowBias);
    void RenderTonemappingWindow(float& exposure, float& gamma, int& tonemapMode, bool& enableHDR);
    void RenderOtherWindows();

    int shadowModeIndex = 0;
    int tonemapModeIndex = 1;  // ✅ Default: ACES
};

#endif