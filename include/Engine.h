#ifndef ENGINE_H
#define ENGINE_H

#include "win_init/RenderWindow.h"

class Engine {
public:
    bool Initialize(HINSTANCE hInstance,
                    std::string window_title,
                    std::string window_class,
                    int width, int height);

    bool ProcessMessages();

    void Update();

    void Render();

private:
    RenderWindow render_window;
};

#endif // ENGINE_H
