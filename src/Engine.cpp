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
                gfx.camera.adjustRotation((float) me.GetPosY() * 0.01f,
                                                                  (float) me.GetPosX() * 0.01f, 0);
            }
        }
    }
    gfx.cat.setUniformScale(5.0f);
    gfx.cube.setPosition(30.0f, 0.0f, 0.0f);
    gfx.cat.setPosition(-40.0f, 5.0f, 20.0f);
    gfx.cube.setUniformScale(1.5f);
    gfx.bar.setPosition(-30.0f, 0.0f, 0.0f);
    gfx.bar.setUniformScale(3.0f);
    gfx.elysia.setUniformScale(2.5f);
    gfx.elysia.setPosition(0.0f, 0.0f, 10.0f);

    gfx.lights[1].setPosition(0.0f, 10.0f, 0.0f);

    const float cubeSpeed = 0.05f;


    if (keyboard.KeyIsPressed('I')) gfx.cube.adjustPosition(0.0f, 0.0f, cubeSpeed * dt);
    if (keyboard.KeyIsPressed('K')) gfx.cube.adjustPosition(0.0f, 0.0f, -cubeSpeed * dt);
    if (keyboard.KeyIsPressed('J')) gfx.cube.adjustPosition(-cubeSpeed * dt, 0.0f, 0.0f);
    if (keyboard.KeyIsPressed('L')) gfx.cube.adjustPosition(cubeSpeed * dt, 0.0f, 0.0f);


    float cameraSpeed = 0.01f;
    if (keyboard.KeyIsPressed('Q')) {
        cameraSpeed = 0.06f;
    }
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
    if (keyboard.KeyIsPressed('C')) {
        DirectX::XMVECTOR lightPosition = gfx.camera.getPositionVector();
        DirectX::XMVECTOR forward = DirectX::XMVectorScale(gfx.camera.getForwardVector(), 2.0f);

        lightPosition = DirectX::XMVectorAdd(lightPosition, forward);
        gfx.lights[0].setPosition(lightPosition);
        gfx.lights[0].setRotation(gfx.camera.getRotationVector());
    }
}
