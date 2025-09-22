#ifndef ERRORLOGGER_H
#define ERRORLOGGER_H

#include "StringConverter.h"
#include <Windows.h>

class ErrorLogger {
public:
    static void Log(std::string message);

    static void Log(HRESULT hr, std::string message);
    static void Log(HRESULT hr, std::wstring message);
};
#endif //ERRORLOGGER_H
