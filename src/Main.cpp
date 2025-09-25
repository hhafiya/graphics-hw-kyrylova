#include "Engine.h"


int APIENTRY wWinMain(HINSTANCE hInstance,
                      HINSTANCE hPrevInstance,
                      LPWSTR lpCmdLine,
                      int nCmdShow) {
    HRESULT hr = CoInitialize(NULL);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to call CoInitialize.");
        return -1;
    }

    Engine engine;
    if (engine.Initialize(hInstance, "Funny Cube", "MyWindow class", 800, 600)) {
        while (engine.ProcessMessages()) {
            engine.Update();
            engine.Render();
        }
    };
    return 0;
}
