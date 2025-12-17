#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>

namespace PocoWebFramework {

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

class Logger {
public:
    Logger(const std::string& logPath, LogLevel minLevel = LogLevel::INFO);
    ~Logger();
    
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);
    
    void setLevel(LogLevel level);
    LogLevel getLevel() const;
    
    // For testing: get the log file path
    std::string getLogPath() const;
    
private:
    void log(LogLevel level, const std::string& message);
    std::string levelToString(LogLevel level) const;
    std::string getCurrentTimestamp() const;
    void rotate();
    
    std::string _logPath;
    LogLevel _minLevel;
    std::ofstream _logFile;
    std::mutex _mutex;
};

} // namespace PocoWebFramework

#endif // LOGGER_H
