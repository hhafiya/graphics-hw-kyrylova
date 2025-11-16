#ifndef IMGUIMANAGER_H
#define IMGUIMANAGER_H

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>

class ShadowMap;

class ImGuiManager {
public:
    ImGuiManager() = default;
    ~ImGuiManager();

    bool Initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* deviceContext);
    void Render(ShadowMap& shadowMap, float& shadowBias);
    static void Shutdown();

private:
    void RenderShadowWindow(ShadowMap& shadowMap, float& shadowBias);
    void RenderOtherWindows();

    int shadowModeIndex = 0;
};

#endif //IMGUIMANAGER_H
