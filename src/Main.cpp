#include "Engine.h"


int APIENTRY wWinMain(HINSTANCE hInstance,
                      HINSTANCE hPrevInstance,
                      LPWSTR lpCmdLine,
                      int nCmdShow) {
    Engine engine;
    if (engine.Initialize(hInstance, "Window", "MyWindow class", 800, 600)) {
        while (engine.ProcessMessages()) {
            engine.Update();
            engine.Render();
        }
    };
    return 0;
}
