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

void ImGuiManager::Render(ShadowMap& shadowMap, float& shadowBias,
            float& exposure, float& gamma, int& tonemapMode, bool& enableHDR) {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    RenderShadowWindow(shadowMap, shadowBias);
    RenderTonemappingWindow(exposure, gamma, tonemapMode, enableHDR);  // ✅ Новий виклик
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
            case 0: shadowMap.SetShadowMode(ShadowMode::PCF_Comparison); break;
            case 1: shadowMap.SetShadowMode(ShadowMode::NoPCF_Comparison); break;
            case 2: shadowMap.SetShadowMode(ShadowMode::PCF_NoComparison); break;
            case 3: shadowMap.SetShadowMode(ShadowMode::NoPCF_NoComparison); break;
        }
    }

    ImGui::End();
}

void ImGuiManager::RenderTonemappingWindow(float& exposure, float& gamma, int& tonemapMode, bool& enableHDR) {
    ImGui::Begin("HDR & Tonemapping");

    ImGui::Text("Post-Processing Settings");
    ImGui::Separator();
    ImGui::Spacing();

    // ✅ ГОЛОВНИЙ перемикач HDR
    ImGui::Checkbox("Enable HDR Rendering", &enableHDR);

    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Enable: HDR pipeline with tonemapping");
        ImGui::Text("Disable: Direct LDR rendering (legacy mode)");
        ImGui::EndTooltip();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // ✅ Весь блок tonemapping вимкнений якщо HDR вимкнений
    ImGui::BeginDisabled(!enableHDR);

    // Tonemapping mode selector
    const char* tonemapModes[] = {
        "Reinhard",
        "ACES Filmic",
        "Uncharted 2"
    };

    if (ImGui::Combo("Tonemap Algorithm", &tonemapModeIndex, tonemapModes, IM_ARRAYSIZE(tonemapModes))) {
        tonemapMode = tonemapModeIndex;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Exposure slider
    ImGui::Text("Exposure Control");
    ImGui::SliderFloat("Exposure", &exposure, 0.1f, 5.0f, "%.2f");

    if (ImGui::IsItemHovered() && enableHDR) {
        ImGui::BeginTooltip();
        ImGui::Text("Controls overall brightness of the scene");
        ImGui::EndTooltip();
    }

    ImGui::Spacing();

    // Gamma slider
    ImGui::Text("Gamma Correction");
    ImGui::SliderFloat("Gamma", &gamma, 1.8f, 2.6f, "%.2f");

    if (ImGui::IsItemHovered() && enableHDR) {
        ImGui::BeginTooltip();
        ImGui::Text("Standard sRGB gamma is 2.2");
        ImGui::EndTooltip();
    }

    ImGui::EndDisabled();  // Кінець disabled блоку

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // ✅ Статус індикатор
    if (enableHDR) {
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "● HDR Pipeline Active");
        ImGui::Spacing();

        // Algorithm descriptions
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 1.0f, 1.0f), "Algorithm Info:");
        switch (tonemapModeIndex) {
            case 0:
                ImGui::BulletText("Reinhard: Simple and fast");
                ImGui::BulletText("Can wash out colors");
                break;
            case 1:
                ImGui::BulletText("ACES: Industry standard");
                ImGui::BulletText("Best color preservation");
                ImGui::BulletText("Recommended for most scenes");
                break;
            case 2:
                ImGui::BulletText("Uncharted 2: Filmic look");
                ImGui::BulletText("Good highlight roll-off");
                break;
        }

        ImGui::Spacing();
        ImGui::Text("Pipeline:");
        ImGui::BulletText("Render to HDR buffer (R16G16B16A16)");
        ImGui::BulletText("Apply tonemapping");
        ImGui::BulletText("Gamma correction");
        ImGui::BulletText("Output to screen");
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.0f, 1.0f), "● LDR Mode (Legacy)");
        ImGui::Spacing();
        ImGui::Text("Direct rendering to screen buffer");
        ImGui::BulletText("No HDR buffer");
        ImGui::BulletText("No tonemapping");
        ImGui::BulletText("Colors clamped to [0-1]");
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(Like it was before HDR)");
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Reset button
    if (ImGui::Button("Reset to Defaults", ImVec2(-1, 0))) {
        exposure = 1.0f;
        gamma = 2.2f;
        tonemapModeIndex = 1; // ACES
        tonemapMode = 1;
        enableHDR = true;
    }

    ImGui::End();
}

void ImGuiManager::RenderOtherWindows() {
    // Тут можна додати інші вікна ImGui
}

void ImGuiManager::Shutdown() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}