#ifndef ENGINE_H
#define ENGINE_H

#include "win_init/RenderWindow.h"
#include "Timer.h"

class Engine {
public:
    Engine()
        : keyboard(render_window.GetKeyboard()),
          mouse(render_window.GetMouse()),
          gfx(render_window.GetGraphics()) {}

    bool Initialize(HINSTANCE hInstance,
                    std::string window_title,
                    std::string window_class,
                    int width, int height);

    bool ProcessMessages();

    void Update();

    void Render();

private:
    RenderWindow render_window;
    KeyboardClass &keyboard;
    MouseClass &mouse;
    Graphics &gfx;
    Timer timer;
};

#endif // ENGINE_H
