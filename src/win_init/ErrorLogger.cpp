#include "ErrorLogger.h"
#include "StringHelper.h"
#include <comdef.h>
#include <sstream>

void ErrorLogger::Log(const std::string& message) {
    std::string error_message = "Error: " + message;
    MessageBoxA(nullptr, error_message.c_str(), "Error", MB_ICONERROR);
}

void ErrorLogger::Log(HRESULT hr, const std::string& message) {
    _com_error error(hr);
    std::wstringstream ws;
    ws << L"Error: "
            << StringHelper::StringToWide(message)
            << L"\n"
            << error.ErrorMessage();
    std::wstring error_message = ws.str();

    MessageBoxW(nullptr, error_message.c_str(), L"Error", MB_ICONERROR);
}

void ErrorLogger::Log(HRESULT hr, const std::wstring& message) {
    _com_error error(hr);
    std::wstringstream ws;
    ws << L"Error: "
            << message
            << L"\n"
            << error.ErrorMessage();
    std::wstring error_message = ws.str();

    MessageBoxW(nullptr, error_message.c_str(), L"Error", MB_ICONERROR);
}
