#ifndef ERRORLOGGER_H
#define ERRORLOGGER_H
#include <Windows.h>
#include <string>

class ErrorLogger {
public:
    static void Log(const std::string& message);

    static void Log(HRESULT hr, const std::string& message);
    static void Log(HRESULT hr, const std::wstring& message);
};
#endif //ERRORLOGGER_H
