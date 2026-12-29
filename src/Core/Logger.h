#pragma once

#include <fstream>
#include <string>

// Note: Avoid naming enumerator `ERROR` because <windows.h> defines `#define ERROR 0`.
enum class LogLevel {
    Info,
    Warning,
    Error
};

class Logger {
private:
    static std::ofstream logFile;
    static bool fileLoggingEnabled;

    static std::string getTimestamp();
    static std::string levelToString(LogLevel level);

public:
    static void init(const std::string& logFilePath = "");

    static void logInfo(const std::string& message);
    static void logWarning(const std::string& message);
    static void logError(const std::string& message);

    static void log(LogLevel level, const std::string& message);
    static void checkGLError(const std::string& location);

    static void close();
};
