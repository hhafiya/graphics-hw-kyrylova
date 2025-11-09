#include "RenderWindow.h"
#include "StringHelper.h"
#include <memory>

bool RenderWindow::Initialize(HINSTANCE m_hInstance,
                              std::string &m_window_title,
                              std::string &m_window_class,
                              int m_width, int m_height) {
    hInstance = m_hInstance;
    window_title = m_window_title;
    window_class = m_window_class;
    width = m_width;
    height = m_height;
    window_title_wide = StringHelper::StringToWide(window_title);
    window_class_wide = StringHelper::StringToWide(window_class);

    RegisterWindowClass();

    RECT wr = {0, 0, width, height};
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
        nullptr,
        nullptr,
        hInstance,
        this);

    if (handle == nullptr) {
        ErrorLogger::Log(GetLastError(), "CreateWindowEx failed for window: " + window_title);
        return false;
    }

    //raw mouse input
    static bool raw_input_initialized = false;
    if (raw_input_initialized == false) {
        RAWINPUTDEVICE rid;

        rid.usUsagePage = 0x01; //Mouse
        rid.usUsage = 0x02;
        rid.dwFlags = 0;
        rid.hwndTarget = nullptr;

        if (RegisterRawInputDevices(&rid, 1, sizeof(rid)) == FALSE) {
            ErrorLogger::Log(GetLastError(), "Failed to register raw input devices.");
            exit(-1);
        }

        raw_input_initialized = true;
    }

    ShowWindow(handle, SW_SHOW);
    SetForegroundWindow(handle);
    SetFocus(handle);

    return true;
}

RenderWindow::~RenderWindow() {
    if (handle != nullptr) {
        DestroyWindow(handle);
        UnregisterClassW(window_class_wide.c_str(), hInstance);
    }
}

void RenderWindow::SetInputDevices(KeyboardClass* kb, MouseClass* ms) {
    keyboard = kb;
    mouse = ms;
}

bool RenderWindow::ProcessMessages() {
    MSG message = {};

    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);

        if (message.message == WM_QUIT) {
            return false;
        }
    }
    return true;
}

void RenderWindow::RegisterWindowClass() {
    WNDCLASSEX wc = {};

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = window_class_wide.c_str();

    RegisterClassEx(&wc);
}

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK RenderWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam)) {
        return true;
    }

    RenderWindow *pThis = nullptr;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT *cs = reinterpret_cast<CREATESTRUCT *>(lParam);
        pThis = reinterpret_cast<RenderWindow *>(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
    } else {
        pThis = reinterpret_cast<RenderWindow *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (pThis)
        return pThis->HandleMessage(hwnd, uMsg, wParam, lParam);
    else
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT RenderWindow::HandleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CLOSE: {
            DestroyWindow(handle);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
        //Keyboard Messages
        case WM_CHAR: {
            unsigned char ch = static_cast<unsigned char>(wParam);
            if (keyboard->IsCharsAutoRepeat()) {
                keyboard->OnChar(ch);
            } else {
                const bool wasPressed = lParam & 0x40000000;
                if (!wasPressed) {
                    keyboard->OnChar(ch);
                }
            }
            return 0;
        }
        case WM_KEYDOWN: {
            UINT vk = static_cast<UINT>(wParam);
            const UINT sc = (lParam >> 16) & 0xFF; // scan code
            const bool wasPressed = (lParam & 0x40000000) != 0;

            if (vk == VK_SHIFT) {
                const UINT lsc = MapVirtualKey(VK_LSHIFT, MAPVK_VK_TO_VSC);
                const UINT rsc = MapVirtualKey(VK_RSHIFT, MAPVK_VK_TO_VSC);
                if (sc == lsc) vk = VK_LSHIFT;
                else if (sc == rsc) vk = VK_RSHIFT;
            }

            if (keyboard->IsKeysAutoRepeat() || !wasPressed) {
                keyboard->OnKeyPressed(static_cast<unsigned char>(vk));
            }
            return 0;
        }
        case WM_KEYUP: {
            UINT vk = static_cast<UINT>(wParam);
            const UINT sc = (lParam >> 16) & 0xFF;

            if (vk == VK_SHIFT) {
                const UINT lsc = MapVirtualKey(VK_LSHIFT, MAPVK_VK_TO_VSC);
                const UINT rsc = MapVirtualKey(VK_RSHIFT, MAPVK_VK_TO_VSC);
                if (sc == lsc) vk = VK_LSHIFT;
                else if (sc == rsc) vk = VK_RSHIFT;
            }

            keyboard->OnKeyReleased(static_cast<unsigned char>(vk));
            return 0;
        }
        //Mouse messages
        case WM_MOUSEMOVE: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse->OnMouseMove(x, y);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse->OnLeftPressed(x, y);
            return 0;
        }
        case WM_RBUTTONDOWN: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse->OnRightPressed(x, y);
            return 0;
        }
        case WM_MBUTTONDOWN: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse->OnMiddlePressed(x, y);
            return 0;
        }
        case WM_LBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse->OnLeftReleased(x, y);
            return 0;
        }
        case WM_RBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse->OnRightReleased(x, y);
            return 0;
        }
        case WM_MBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse->OnMiddleReleased(x, y);
            return 0;
        }
        case WM_MOUSEWHEEL: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            if (GET_WHEEL_DELTA_WPARAM(wParam) > 0) {
                mouse->OnWheelUp(x, y);
            } else if (GET_WHEEL_DELTA_WPARAM(wParam) < 0) {
                mouse->OnWheelDown(x, y);
            }
            return 0;
        }
        case WM_INPUT: {
            UINT dataSize;
            GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, NULL, &dataSize, sizeof(RAWINPUTHEADER));

            if (dataSize > 0) {
                std::unique_ptr<BYTE[]> rawdata = std::make_unique<BYTE[]>(dataSize);
                if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, rawdata.get(), &dataSize,
                                    sizeof(RAWINPUTHEADER)) == dataSize) {
                    RAWINPUT *raw = reinterpret_cast<RAWINPUT *>(rawdata.get());
                    if (raw->header.dwType == RIM_TYPEMOUSE) {
                        mouse->OnMouseMoveRaw(raw->data.mouse.lLastX, raw->data.mouse.lLastY);
                    }
                }
            }

            return DefWindowProc(hwnd, uMsg, wParam, lParam);
        }
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
