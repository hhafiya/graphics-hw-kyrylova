#include "ImGuiManager.h"
#include "ShadowMap.h"
#include "MeshSystem.h"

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

void ImGuiManager::Render(ShadowMap& shadowMap, MeshSystem& meshSystem,
                          float& shadowBias, float& exposure, float& gamma, int& tonemapMode) {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    RenderShadowWindow(shadowMap, shadowBias);
    RenderTonemappingWindow(exposure, gamma, tonemapMode);
    RenderPBRWindow(meshSystem);
    RenderOtherWindows();

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void ImGuiManager::RenderShadowWindow(ShadowMap& shadowMap, float& shadowBias) {
    ImGui::Begin("Shadow Settings");

    ImGui::Text("Shadow Configuration");
    ImGui::Separator();

    ImGui::DragFloat("Bias", &shadowBias, 0.00001f, 0.0f, 0.1f, "%.5f");
    ImGui::Spacing();

    const char* shadowModes[] = {
        "PCF + Comparison",
        "No PCF + Comparison",
        "PCF + No Comparison",
        "No PCF + No Comparison",
    };

    if (ImGui::Combo("Shadow Mode", &shadowModeIndex, shadowModes, IM_ARRAYSIZE(shadowModes))) {
        switch (shadowModeIndex) {
            case 0: shadowMap. SetShadowMode(ShadowMode::PCF_Comparison); break;
            case 1: shadowMap.SetShadowMode(ShadowMode::NoPCF_Comparison); break;
            case 2: shadowMap.SetShadowMode(ShadowMode::PCF_NoComparison); break;
            case 3: shadowMap. SetShadowMode(ShadowMode::NoPCF_NoComparison); break;
        }
    }

    ImGui::End();
}

void ImGuiManager::RenderTonemappingWindow(float& exposure, float& gamma, int& tonemapMode) {
    ImGui::Begin("Tonemapping");

    ImGui::Text("Post-Processing Settings");
    ImGui::Separator();
    ImGui::Spacing();

    const char* tonemapModes[] = {
        "None (Raw HDR)",
        "Reinhard",
        "ACES",
        "Uncharted 2"
    };

    if (ImGui::Combo("Tonemap Algorithm", &tonemapModeIndex, tonemapModes, IM_ARRAYSIZE(tonemapModes))) {
        tonemapMode = tonemapModeIndex;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Exposure Control");
    ImGui::SliderFloat("Exposure", &exposure, 0.1f, 5.0f, "%.2f");

    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Controls overall brightness of the scene");
        ImGui::EndTooltip();
    }

    ImGui::Spacing();

    ImGui::Text("Gamma Correction");
    ImGui::SliderFloat("Gamma", &gamma, 1.8f, 2.6f, "%.2f");

    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Standard sRGB gamma is 2. 2");
        ImGui::EndTooltip();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (tonemapMode != 0) {
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "● Tonemapping Active");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(%s)", tonemapModes[tonemapMode]);
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.0f, 1.0f), "● Raw HDR (No Tonemap)");
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Reset to Defaults", ImVec2(-1, 0))) {
        exposure = 0.45f;
        gamma = 2.2f;
        tonemapModeIndex = 2;
        tonemapMode = 2;
    }

    ImGui::End();
}

void ImGuiManager::RenderPBRWindow(MeshSystem& meshSystem) {
    ImGui::Begin("PBR Settings");

    ImGui::Text("Rendering Mode");
    ImGui::Separator();
    ImGui::Spacing();

    bool previousMode = usePBRMode;
    ImGui::Checkbox("Use PBR Rendering", &usePBRMode);

    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Enable physically-based rendering");
        ImGui::EndTooltip();
    }

    if (previousMode != usePBRMode) {
        meshSystem.SetPBRMode(usePBRMode);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (usePBRMode) {
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "● PBR Mode Active");
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.0f, 1.0f), "● Blinn-Phong Mode Active");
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