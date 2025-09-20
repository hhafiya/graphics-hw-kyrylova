#include "Engine.h"

bool Engine::Initialize(HINSTANCE hInstance,
                        std::string window_title,
                        std::string window_class,
                        int width, int height) {
    return this->render_window.Initialize(hInstance,
                                          window_title,
                                          window_class,
                                          width, height);
}

bool Engine::ProcessMessages() {
    return this->render_window.ProcessMessages();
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
        if (me.GetType() == MouseEvent::EventType::WheelUp) {
            ErrorLogger::Log("wHEEL UP");
        }
        if (me.GetType() == MouseEvent::EventType::WheelDown) {
            ErrorLogger::Log("wHEEL DOWN");
        }
    }
}
