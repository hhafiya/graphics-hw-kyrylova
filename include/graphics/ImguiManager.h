#ifndef IMGUIMANAGER_H
#define IMGUIMANAGER_H

#include <d3d11.h>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

class ShadowMap;
class MeshSystem;

class ImGuiManager {
public:
    ImGuiManager() = default;
    ~ImGuiManager();

    bool Initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* deviceContext);

    void Render(ShadowMap& shadowMap, MeshSystem& meshSystem,
                float& shadowBias, float& exposure, float& gamma, int& tonemapMode);

    void Shutdown();

private:
    void RenderShadowWindow(ShadowMap& shadowMap, float& shadowBias);
    void RenderTonemappingWindow(float& exposure, float& gamma, int& tonemapMode);
    void RenderPBRWindow(MeshSystem& meshSystem);
    void RenderOtherWindows();

    int shadowModeIndex = 0;
    int tonemapModeIndex = 2;
    bool usePBRMode = true;
};

#endif // IMGUIMANAGER_H