#include "Engine.h"

bool Engine::Initialize(HINSTANCE hInstance,
                        std::string window_title,
                        std::string window_class,
                        int width, int height) {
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
    while (!render_window.GetKeyboard().CharBufferIsEmpty()) {
        unsigned char ch = render_window.GetKeyboard().ReadChar();
    }
    while (!render_window.GetKeyboard().KeyBufferIsEmpty()) {
        KeyboardEvent keyboard_event = render_window.GetKeyboard().ReadKey();
        unsigned char keycode = keyboard_event.GetKeyCode();
    }
    while (!render_window.GetMouse().EventBufferIsEmpty()) {
        MouseEvent me = render_window.GetMouse().ReadEvent();
    }

}
