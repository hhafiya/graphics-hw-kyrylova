#ifndef ERRORLOGGER_H
#define ERRORLOGGER_H
#include "COMexception.h"
#include <Windows.h>
#include <string>

class ErrorLogger {
public:
    static void Log(std::string message);

    static void Log(HRESULT hr, std::string message);
    static void Log(HRESULT hr, std::wstring message);

    static void Log(COMException &exception);
};
#endif //ERRORLOGGER_H
