#include "Logger.h"
#include <chrono>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <filesystem>

namespace PocoWebFramework {

Logger::Logger(const std::string& logPath, LogLevel minLevel)
    : _logPath(logPath), _minLevel(minLevel) {
    
    // Create directory if it doesn't exist
    std::filesystem::path path(logPath);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }
    
    // Open log file in append mode
    _logFile.open(_logPath, std::ios::app);
    if (!_logFile.is_open()) {
        std::cerr << "Failed to open log file: " << _logPath << std::endl;
    }
}

Logger::~Logger() {
    if (_logFile.is_open()) {
        _logFile.close();
    }
}

void Logger::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::warning(const std::string& message) {
    log(LogLevel::WARNING, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void Logger::critical(const std::string& message) {
    log(LogLevel::CRITICAL, message);
}

void Logger::setLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(_mutex);
    _minLevel = level;
}

LogLevel Logger::getLevel() const {
    return _minLevel;
}

std::string Logger::getLogPath() const {
    return _logPath;
}

void Logger::log(LogLevel level, const std::string& message) {
    // Check if this message should be logged based on level
    if (level < _minLevel) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(_mutex);
    
    if (_logFile.is_open()) {
        std::string timestamp = getCurrentTimestamp();
        std::string levelStr = levelToString(level);
        
        // Format: [timestamp] [LEVEL] message
        _logFile << "[" << timestamp << "] [" << levelStr << "] " << message << std::endl;
        _logFile.flush(); // Ensure message is written immediately
    }
}

std::string Logger::levelToString(LogLevel level) const {
    switch (level) {
        case LogLevel::DEBUG:    return "DEBUG";
        case LogLevel::INFO:     return "INFO";
        case LogLevel::WARNING:  return "WARNING";
        case LogLevel::ERROR:    return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
        default:                 return "UNKNOWN";
    }
}

std::string Logger::getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    
    return ss.str();
}

void Logger::rotate() {
    // Placeholder for log rotation functionality
    // This would implement size-based or time-based rotation
    // For now, we just keep appending to the same file
}

} // namespace PocoWebFramework
