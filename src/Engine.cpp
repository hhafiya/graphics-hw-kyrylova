#include "Engine.h"
#include <fstream>
#include <iostream>

bool Engine::Initialize(HINSTANCE hInstance,
                        std::string window_title,
                        std::string window_class,
                        int width, int height) {
    timer.Start();
    if (!render_window.Initialize(hInstance,
                                        window_title,
                                        window_class,
                                        width, height)) {
        return false;
    };

    render_window.SetInputDevices(&keyboard, &mouse);

    HWND hwnd = render_window.GetHWND();
    if (!gfx.Initialize(hwnd, width, height)) {
        return false;
    }
    return true;
}

bool Engine::ProcessMessages() {
    return render_window.ProcessMessages();
}

void Engine::Render() {
    gfx.Render();
}

void Engine::Update() {
    float dt = timer.GetMilisecondsElapsed();
    timer.Restart();
    while (!keyboard.CharBufferIsEmpty()) {
        unsigned char ch = keyboard.ReadChar();
    }
    while (!keyboard.KeyBufferIsEmpty()) {
        KeyboardEvent keyboard_event = keyboard.ReadKey();
        unsigned char keycode = keyboard_event.GetKeyCode();
    }
    while (!mouse.EventBufferIsEmpty()) {
        MouseEvent me = mouse.ReadEvent();
        if (mouse.IsRightDown()) {
            if (me.GetType() == MouseEvent::EventType::RAW_MOVE) {
                gfx.camera.AdjustRotation((float) me.GetPosY() * 0.01f,
                                                                  (float) me.GetPosX() * 0.01f, 0);
            }
        }
    }
    gfx.cat.SetUniformScale(5.0f);
    gfx.cube.SetPosition(30.0f, 0.0f, 0.0f);
    gfx.cat.SetPosition(-40.0f, 4.0f, 20.0f);
    gfx.cube.SetUniformScale(1.5f);
    gfx.bar.SetPosition(-30.0f, 0.0f, 0.0f);
    gfx.bar.SetUniformScale(3.0f);
    gfx.elysia.SetUniformScale(2.5f);
    gfx.jinx.SetUniformScale(0.04f);
    gfx.jinx.SetPosition(5.0f, 0.0f, 10.0f);

    gfx.blackCat.SetUniformScale(4.0f);
    gfx.blackCat.SetPosition(10.0f, 0.0f, 10.0f);

    gfx.sqr.SetPosition(5.0f, 3.0f, 23.0f);
    gfx.sqr2.SetPosition(5.0f, 3.0f, 26.0f);
    gfx.potion.SetUniformScale(2.0f);
    gfx.potion.SetPosition(5.0f, 5.0f, 29.0f);

    gfx.elysia.SetPosition(0.0f, 0.0f, 10.0f);
    gfx.pointlight2.SetPosition(2.0f, 6.0f, 8.0f);
    gfx.pointlight3.SetPosition(-1.0f, 4.0f, 8.0f);


    float cameraSpeed = 0.01f;
    if (keyboard.KeyIsPressed('Q')) {
        cameraSpeed = 0.06f;
    }
    if (keyboard.KeyIsPressed('W')) {
        gfx.camera.AdjustPosition(
        DirectX::XMVectorScale(gfx.camera.GetForwardVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed('S')) {
        gfx.camera.AdjustPosition(
            DirectX::XMVectorScale(gfx.camera.GetBackwardVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed('A')) {
        gfx.camera.AdjustPosition(
            DirectX::XMVectorScale(gfx.camera.GetLeftVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed('D')) {
        gfx.camera.AdjustPosition(
            DirectX::XMVectorScale(gfx.camera.GetRightVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed(VK_SPACE)) {
        gfx.camera.AdjustPosition(0.0f, cameraSpeed * dt, 0.0f);
    }
    if (keyboard.KeyIsPressed(VK_LSHIFT)) {
        gfx.camera.AdjustPosition(0.0f, -cameraSpeed * dt, 0.0f);
    }

    if (keyboard.KeyIsPressed(VK_F1)) {
        gfx.shadowMap.SetShadowMode(ShadowMode::NoPCF_NoComparison);
    }
    if (keyboard.KeyIsPressed(VK_F2)) {
        gfx.shadowMap.SetShadowMode(ShadowMode::PCF_NoComparison);
    }
    if (keyboard.KeyIsPressed(VK_F3)) {
        gfx.shadowMap.SetShadowMode(ShadowMode::NoPCF_Comparison);
    }
    if (keyboard.KeyIsPressed(VK_F4)) {
        gfx.shadowMap.SetShadowMode(ShadowMode::PCF_Comparison);
    }

    if (keyboard.KeyIsPressed('1')) activeLightIndex = 0;
    if (keyboard.KeyIsPressed('2')) activeLightIndex = 1;
    if (keyboard.KeyIsPressed('3')) activeLightIndex = 2;

    if (keyboard.KeyIsPressed('C')) {
        const auto& activeLight = gfx.lights[activeLightIndex];
        DirectX::XMVECTOR camPos = gfx.camera.GetPositionVector();
        float distanceFromCamera = 3.0f;
        DirectX::XMVECTOR offset = DirectX::XMVectorScale(gfx.camera.GetForwardVector(), distanceFromCamera);
        DirectX::XMVECTOR newPos = DirectX::XMVectorAdd(camPos, offset);

        switch (activeLight->type) {
            case LightType::Point:
                activeLight->SetPosition(newPos);
                activeLight->SetRotation(gfx.camera.GetRotationVector());
            break;

            case LightType::Spot:
                activeLight->SetPosition(newPos);
                activeLight->SetSpotDirection(gfx.camera.GetForwardVector());
                activeLight->SetRotation(gfx.camera.GetRotationVector());
            break;

            case LightType::Directional:
                activeLight->SetPosition(newPos);
                activeLight->SetDirection(gfx.camera.GetForwardVector());
                activeLight->SetRotation(gfx.camera.GetRotationVector());
            break;
        }
    }

}
