#include "Engine.h"

bool Engine::Initialize(HINSTANCE hInstance,
                        std::string window_title,
                        std::string window_class,
                        int width, int height) {
    timer.Start();
    if (!this->render_window.Initialize(hInstance,
                                        window_title,
                                        window_class,
                                        width, height)) {
        return false;
    };
    HWND hwnd = render_window.GetHWND();
    if (!render_window.GetGraphics().Initialize(hwnd, width, height)) {
        return false;
    }
    return true;
}

bool Engine::ProcessMessages() {
    return this->render_window.ProcessMessages();
}

void Engine::Render() {
    render_window.GetGraphics().Render();
}


void Engine::Update() {
    float dt = timer.GetMilisecondsElapsed();
    timer.Restart();
    while (!render_window.GetKeyboard().CharBufferIsEmpty()) {
        unsigned char ch = render_window.GetKeyboard().ReadChar();
    }
    while (!render_window.GetKeyboard().KeyBufferIsEmpty()) {
        KeyboardEvent keyboard_event = render_window.GetKeyboard().ReadKey();
        unsigned char keycode = keyboard_event.GetKeyCode();
    }
    while (!render_window.GetMouse().EventBufferIsEmpty()) {
        MouseEvent me = render_window.GetMouse().ReadEvent();
        if (render_window.GetMouse().IsRightDown()) {
            if (me.GetType() == MouseEvent::EventType::RAW_MOVE) {
                render_window.GetGraphics().camera.adjustRotation((float) me.GetPosY() * 0.01f,
                                                                  (float) me.GetPosX() * 0.01f, 0);
            }
        }
    }

    const float cameraSpeed = 0.001f;
    if (render_window.GetKeyboard().KeyIsPressed('W')) {
        render_window.GetGraphics().camera.adjustPosition(
            render_window.GetGraphics().camera.getForwardVector() * cameraSpeed * dt);
    }

    if (render_window.GetKeyboard().KeyIsPressed('S')) {
        render_window.GetGraphics().camera.adjustPosition(
            render_window.GetGraphics().camera.getBackwardVector() * cameraSpeed * dt);
    }

    if (render_window.GetKeyboard().KeyIsPressed('A')) {
        render_window.GetGraphics().camera.adjustPosition(
            render_window.GetGraphics().camera.getLeftVector() * cameraSpeed * dt);
    }

    if (render_window.GetKeyboard().KeyIsPressed('D')) {
        render_window.GetGraphics().camera.adjustPosition(
            render_window.GetGraphics().camera.getRightVector() * cameraSpeed * dt);
    }

    if (render_window.GetKeyboard().KeyIsPressed(VK_SPACE)) {
        render_window.GetGraphics().camera.adjustPosition(0.0f, cameraSpeed * dt, 0.0f);
    }
    if (render_window.GetKeyboard().KeyIsPressed(VK_LSHIFT)) {
        render_window.GetGraphics().camera.adjustPosition(0.0f, -cameraSpeed * dt, 0.0f);
    }
}
