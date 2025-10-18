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
    timer.Restart();
    gfx.Render();
    float frameTime = timer.GetMilisecondsElapsed();
    std::cout << "Frame time: " << frameTime << " ms\n";
    std::ofstream file("frametimes_100000_with.txt", std::ios::app);
    if (file.is_open()) {
        file << frameTime << "\n";
        file.close();
    }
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
                gfx.camera.adjustRotation((float) me.GetPosY() * 0.01f,
                                                                  (float) me.GetPosX() * 0.01f, 0);
            }
        }
    }
    gfx.cat.setUniformScale(10.0f);
    gfx.cube.setPosition(50.0f, 0.0f, 0.0f);
    // gfx.cube.setUniformScale(3.0f);
    gfx.bloom.setUniformScale(0.04f);
    gfx.bloom.setPosition(0.0f, 0.0f, 5.0f);
    gfx.gameObject.setPosition(-30.0f, 0.0f, 0.0f);


    const float cameraSpeed = 0.01f;
    if (keyboard.KeyIsPressed('W')) {
        gfx.camera.adjustPosition(
        DirectX::XMVectorScale(gfx.camera.getForwardVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed('S')) {
        gfx.camera.adjustPosition(
            DirectX::XMVectorScale(gfx.camera.getBackwardVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed('A')) {
        gfx.camera.adjustPosition(
            DirectX::XMVectorScale(gfx.camera.getLeftVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed('D')) {
        gfx.camera.adjustPosition(
            DirectX::XMVectorScale(gfx.camera.getRightVector(), cameraSpeed * dt));
    }

    if (keyboard.KeyIsPressed(VK_SPACE)) {
        gfx.camera.adjustPosition(0.0f, cameraSpeed * dt, 0.0f);
    }
    if (keyboard.KeyIsPressed(VK_LSHIFT)) {
        gfx.camera.adjustPosition(0.0f, -cameraSpeed * dt, 0.0f);
    }
}
