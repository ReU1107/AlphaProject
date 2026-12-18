#include "Logger.h"
#include <Windows.h>
#include <iostream>

namespace Alpha
{
    void Logger::Dispatch(ELogLevel level, const char* file, int line, StringView message)
    {
        // ログ成形
        String output = std::format(
            "[{}] {}({}): {}\n",
            GetLevelTag(level),
            file,
            line,
            message
        );

        std::cerr << output.c_str();
    }

    StringView Logger::GetLevelTag(ELogLevel level)
    {
        switch (level)
        {
            case ELogLevel::Info:    return "INFO";
            case ELogLevel::Warning: return "WARN";
            case ELogLevel::Error:   return "ERR ";
            case ELogLevel::Fatal:   return "FATA";
        }
        return "UNKNOWN";
    }
}