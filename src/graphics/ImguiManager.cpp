#include "ImGuiManager.h"
#include "ShadowMap.h"

ImGuiManager::~ImGuiManager() {
    Shutdown();
}

bool ImGuiManager::Initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* deviceContext) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device, deviceContext);
    ImGui::StyleColorsDark();

    return true;
}

void ImGuiManager::Render(ShadowMap& shadowMap, float& shadowBias) {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    RenderShadowWindow(shadowMap, shadowBias);
    RenderOtherWindows();

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void ImGuiManager::RenderShadowWindow(ShadowMap& shadowMap, float& shadowBias) {
    ImGui::Begin("Shadow");

    ImGui::DragFloat("Bias", &shadowBias, 0.00001f, 0.0f, 0.1f, "%.5f");
    ImGui::Spacing();

    const char* shadowModes[] = {
        "PCF, Comparison",
        "No PCF, Comparison",
        "PCF, No Comparison",
        "No PCF, No Comparison",
    };

    if (ImGui::Combo("Shadow Mode", &shadowModeIndex, shadowModes, IM_ARRAYSIZE(shadowModes))) {
        switch (shadowModeIndex) {
            case 0: shadowMap.SetShadowMode(ShadowMode::PCF_Comparison); break;
            case 1: shadowMap.SetShadowMode(ShadowMode::NoPCF_Comparison); break;
            case 2: shadowMap.SetShadowMode(ShadowMode::PCF_NoComparison); break;
            case 3: shadowMap.SetShadowMode(ShadowMode::NoPCF_NoComparison); break;
        }
    }

    ImGui::End();
}

void ImGuiManager::RenderOtherWindows() {
}

void ImGuiManager::Shutdown() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}
