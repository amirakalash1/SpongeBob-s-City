#include "Logger.h"

#include <GL/freeglut.h>

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

std::ofstream Logger::logFile;
bool Logger::fileLoggingEnabled = false;

static const char* glErrorToString(GLenum err) {
    switch (err) {
        case GL_INVALID_ENUM:      return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE:     return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
        case GL_STACK_OVERFLOW:    return "GL_STACK_OVERFLOW";
        case GL_STACK_UNDERFLOW:   return "GL_STACK_UNDERFLOW";
        case GL_OUT_OF_MEMORY:     return "GL_OUT_OF_MEMORY";
        default:                   return "UNKNOWN_GL_ERROR";
    }
}

std::string Logger::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm timeInfo{};
#ifdef _MSC_VER
    localtime_s(&timeInfo, &nowTime);
#else
    localtime_r(&nowTime, &timeInfo);
#endif
    std::ostringstream oss;
    oss << std::put_time(&timeInfo, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARNING";
        case LogLevel::Error:   return "ERROR";
        default:                return "UNKNOWN";
    }
}

void Logger::init(const std::string& logFilePath) {
    if (!logFilePath.empty()) {
        if (logFile.is_open()) {
            logFile.close();
        }
        logFile.open(logFilePath, std::ios::out | std::ios::app);
        fileLoggingEnabled = logFile.is_open();
        if (!fileLoggingEnabled) {
            std::cerr << "[" << getTimestamp() << "] [WARNING] Failed to open log file: "
                      << logFilePath << std::endl;
        }
    }
}

void Logger::logInfo(const std::string& message) {
    log(LogLevel::Info, message);
}

void Logger::logWarning(const std::string& message) {
    log(LogLevel::Warning, message);
}

void Logger::logError(const std::string& message) {
    log(LogLevel::Error, message);
}

void Logger::log(LogLevel level, const std::string& message) {
    std::string line = "[" + getTimestamp() + "] [" + levelToString(level) + "] " + message;
    if (level == LogLevel::Error) {
        std::cerr << line << std::endl;
    } else {
        std::cout << line << std::endl;
    }

    if (fileLoggingEnabled && logFile.is_open()) {
        logFile << line << std::endl;
        logFile.flush();
    }
}

void Logger::checkGLError(const std::string& location) {
    GLenum err = glGetError();
    while (err != GL_NO_ERROR) {
        logError("OpenGL error at " + location + ": " + std::to_string(err) +
                 " (" + glErrorToString(err) + ")");
        err = glGetError();
    }
}

void Logger::close() {
    if (logFile.is_open()) {
        logFile.close();
    }
    fileLoggingEnabled = false;
}
