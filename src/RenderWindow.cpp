#include "RenderWindow.h"
#include "StringConverter.h"

bool RenderWindow::Initialize(HINSTANCE hInstance,
    std::string window_title,
    std::string window_class,
    int width, int height)
{
    this->hInstance = hInstance;
    this->window_title = window_title;
    this->window_class = window_class;
    this->width = width;
    this->height = height;
    window_title_wide = StringConverter::StringToWide(window_title);
    window_class_wide = StringConverter::StringToWide(window_class);

    RegisterWindowClass();

    RECT wr = { 0, 0, width, height };
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int winWidth = wr.right - wr.left;
    int winHeight = wr.bottom - wr.top;
    int posX = (screenWidth - winWidth) / 2;
    int posY = (screenHeight - winHeight) / 2;

    handle = CreateWindowEx(
        0,
        window_class_wide.c_str(),
        window_title_wide.c_str(),
        WS_OVERLAPPEDWINDOW,
        posX, posY,
        winWidth, winHeight,
        NULL,
        NULL,
        hInstance,
        NULL);

    if (handle == NULL) {
        ErrorLogger::Log(GetLastError(), "CreateWindowEx failed for window: " + window_title);
        return false;
    }

    ShowWindow(handle, SW_SHOW);
    SetForegroundWindow(handle);
    SetFocus(handle);

    return true;
}

RenderWindow::~RenderWindow() {
    if (handle != NULL) {
        DestroyWindow(handle);
        UnregisterClassW(window_class_wide.c_str(), hInstance);
    }
}

bool RenderWindow::ProcessMessages() {
    MSG message;
    ZeroMemory(&message, sizeof(MSG));

    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);

        if (message.message == WM_QUIT) {
            return false;
        }
    }
    return true;
}

void RenderWindow::RegisterWindowClass() {
    WNDCLASSEX wc;
    ZeroMemory(&wc, sizeof(WNDCLASSEX));

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = window_class_wide.c_str();

    RegisterClassEx(&wc);
}

LRESULT CALLBACK RenderWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}
