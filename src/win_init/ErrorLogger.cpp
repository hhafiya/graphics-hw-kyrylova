#include "ErrorLogger.h"
#include <comdef.h>
#include <sstream>

void ErrorLogger::Log(std::string message) {
    std::string error_message = "Error: " + message;
    MessageBoxA(NULL, error_message.c_str(), "Error", MB_ICONERROR);
}

void ErrorLogger::Log(HRESULT hr, std::string message) {
    _com_error error(hr);
    std::wstringstream ws;
    ws << L"Error: "
            << StringConverter::StringToWide(message)
            << L"\n"
            << error.ErrorMessage();
    std::wstring error_message = ws.str();

    MessageBoxW(NULL, error_message.c_str(), L"Error", MB_ICONERROR);
}

void ErrorLogger::Log(HRESULT hr, std::wstring message) {
    _com_error error(hr);
    std::wstringstream ws;
    ws << L"Error: "
            << message
            << L"\n"
            << error.ErrorMessage();
    std::wstring error_message = ws.str();

    MessageBoxW(NULL, error_message.c_str(), L"Error", MB_ICONERROR);
}

void ErrorLogger::Log(COMException &exception) {
    std::wstring error_message = exception.what();
    MessageBoxW(NULL, error_message.c_str(), L"Error", MB_ICONERROR);
}
