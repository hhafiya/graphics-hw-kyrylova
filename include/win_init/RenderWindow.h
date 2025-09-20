#ifndef RENDERWINDOW_H
#define RENDERWINDOW_H

#include "ErrorLogger.h"
#include "../keyboard/KeyboardClass.h"
#include "../mouse/MouseClass.h"
#include "../graphics/Graphics.h"

class RenderWindow {
public:
    bool Initialize(HINSTANCE hInstance,
                    std::string window_title,
                    std::string window_class,
                    int width, int height);


    bool ProcessMessages();

    ~RenderWindow();

    HWND GetHWND() const { return handle; }
    KeyboardClass &GetKeyboard() { return keyboard; }
    MouseClass &GetMouse() { return mouse; }
    Graphics &GetGraphics() { return gfx; }

private:
    void RegisterWindowClass();

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    LRESULT HandleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    HWND handle = NULL;
    HINSTANCE hInstance = NULL;
    std::string window_title = "";
    std::string window_class = "";
    std::wstring window_title_wide = L"";
    std::wstring window_class_wide = L"";
    int width = 0;
    int height = 0;

protected:
    KeyboardClass keyboard;
    MouseClass mouse;
    Graphics gfx;
};

#endif // RENDERWINDOW_H
