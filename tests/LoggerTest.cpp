#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>
#include "Logger.h"
#include <fstream>
#include <filesystem>
#include <regex>
#include <thread>
#include <chrono>

using namespace PocoWebFramework;

// Test fixture for Logger tests
class LoggerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test directory
        testDir = "test_logs_" + std::to_string(std::time(nullptr));
        std::filesystem::create_directories(testDir);
    }
    
    void TearDown() override {
        // Clean up test files
        if (std::filesystem::exists(testDir)) {
            std::filesystem::remove_all(testDir);
        }
    }
    
    std::string testDir;
    
    // Helper to read log file contents
    std::string readLogFile(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            return "";
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
    
    // Helper to get last line from log file
    std::string getLastLine(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            return "";
        }
        std::string line, lastLine;
        while (std::getline(file, line)) {
            if (!line.empty()) {
                lastLine = line;
            }
        }
        return lastLine;
    }
    
    // Helper to count lines in log file
    int countLines(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            return 0;
        }
        int count = 0;
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty()) {
                count++;
            }
        }
        return count;
    }
};

// Unit test: Basic logging functionality
TEST_F(LoggerTest, BasicLogging) {
    std::string logPath = testDir + "/test.log";
    Logger logger(logPath, LogLevel::INFO);
    
    logger.info("Test message");
    
    std::string content = readLogFile(logPath);
    EXPECT_FALSE(content.empty());
    EXPECT_NE(content.find("Test message"), std::string::npos);
}

// Unit test: Log level filtering
TEST_F(LoggerTest, LogLevelFiltering) {
    std::string logPath = testDir + "/test.log";
    Logger logger(logPath, LogLevel::WARNING);
    
    logger.debug("Debug message");
    logger.info("Info message");
    logger.warning("Warning message");
    
    std::string content = readLogFile(logPath);
    EXPECT_EQ(content.find("Debug message"), std::string::npos);
    EXPECT_EQ(content.find("Info message"), std::string::npos);
    EXPECT_NE(content.find("Warning message"), std::string::npos);
}

// Unit test: All log levels
TEST_F(LoggerTest, AllLogLevels) {
    std::string logPath = testDir + "/test.log";
    Logger logger(logPath, LogLevel::DEBUG);
    
    logger.debug("Debug");
    logger.info("Info");
    logger.warning("Warning");
    logger.error("Error");
    logger.critical("Critical");
    
    std::string content = readLogFile(logPath);
    EXPECT_NE(content.find("[DEBUG]"), std::string::npos);
    EXPECT_NE(content.find("[INFO]"), std::string::npos);
    EXPECT_NE(content.find("[WARNING]"), std::string::npos);
    EXPECT_NE(content.find("[ERROR]"), std::string::npos);
    EXPECT_NE(content.find("[CRITICAL]"), std::string::npos);
}

// Feature: poco-web-framework, Property 40: Log messages include required fields
RC_GTEST_PROP(LoggerPropertyTest, LogMessagesIncludeRequiredFields,
              (const std::string& message)) {
    // Skip empty messages
    RC_PRE(!message.empty());
    
    // Create test directory and log file
    std::string testDir = "test_prop40_" + std::to_string(std::time(nullptr)) + "_" + 
                          std::to_string(rand());
    std::filesystem::create_directories(testDir);
    std::string logPath = testDir + "/test.log";
    
    // Create logger and log message
    Logger logger(logPath, LogLevel::DEBUG);
    logger.info(message);
    
    // Give a moment for file I/O
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    // Read log file
    std::ifstream file(logPath);
    RC_ASSERT(file.is_open());
    
    std::string line;
    std::getline(file, line);
    file.close();
    
    // Verify log format: [timestamp] [LEVEL] message
    // Timestamp format: YYYY-MM-DD HH:MM:SS.mmm
    std::regex logPattern(R"(\[\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\.\d{3}\] \[INFO\] .+)");
    
    // Check that line matches the pattern
    RC_ASSERT(std::regex_match(line, logPattern));
    
    // Check that the message content is present
    RC_ASSERT(line.find(message) != std::string::npos);
    
    // Check that timestamp is present (starts with '[')
    RC_ASSERT(line[0] == '[');
    
    // Check that log level is present
    RC_ASSERT(line.find("[INFO]") != std::string::npos);
    
    // Cleanup
    std::filesystem::remove_all(testDir);
}

// Feature: poco-web-framework, Property 41: Log level filtering
RC_GTEST_PROP(LoggerPropertyTest, LogLevelFiltering,
              (int minLevelInt, int messageLevelInt)) {
    // Map integers to valid log levels (0-4)
    LogLevel minLevel = static_cast<LogLevel>(std::abs(minLevelInt) % 5);
    LogLevel messageLevel = static_cast<LogLevel>(std::abs(messageLevelInt) % 5);
    
    // Create test directory and log file
    std::string testDir = "test_prop41_" + std::to_string(std::time(nullptr)) + "_" + 
                          std::to_string(rand());
    std::filesystem::create_directories(testDir);
    std::string logPath = testDir + "/test.log";
    
    // Create logger with minimum level
    Logger logger(logPath, minLevel);
    
    // Log message at specific level
    std::string testMessage = "Test message level " + std::to_string(messageLevelInt);
    switch (messageLevel) {
        case LogLevel::DEBUG:
            logger.debug(testMessage);
            break;
        case LogLevel::INFO:
            logger.info(testMessage);
            break;
        case LogLevel::WARNING:
            logger.warning(testMessage);
            break;
        case LogLevel::ERROR:
            logger.error(testMessage);
            break;
        case LogLevel::CRITICAL:
            logger.critical(testMessage);
            break;
    }
    
    // Give a moment for file I/O
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    // Read log file
    std::ifstream file(logPath);
    std::string content;
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        content = buffer.str();
        file.close();
    }
    
    // Message should be logged only if messageLevel >= minLevel
    bool shouldBeLogged = messageLevel >= minLevel;
    bool isLogged = content.find(testMessage) != std::string::npos;
    
    RC_ASSERT(shouldBeLogged == isLogged);
    
    // Cleanup
    std::filesystem::remove_all(testDir);
}

// Feature: poco-web-framework, Property 42: File logging appends messages
RC_GTEST_PROP(LoggerPropertyTest, FileLoggingAppendsMessages,
              (const std::vector<std::string>& messages)) {
    // Skip if no messages or too many (for performance)
    RC_PRE(!messages.empty() && messages.size() <= 10);
    
    // Skip empty messages
    for (const auto& msg : messages) {
        RC_PRE(!msg.empty());
    }
    
    // Create test directory and log file
    std::string testDir = "test_prop42_" + std::to_string(std::time(nullptr)) + "_" + 
                          std::to_string(rand());
    std::filesystem::create_directories(testDir);
    std::string logPath = testDir + "/test.log";
    
    // Create logger
    Logger logger(logPath, LogLevel::INFO);
    
    // Log all messages
    for (const auto& message : messages) {
        logger.info(message);
    }
    
    // Give a moment for file I/O
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // Read log file
    std::ifstream file(logPath);
    RC_ASSERT(file.is_open());
    
    std::vector<std::string> loggedLines;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            loggedLines.push_back(line);
        }
    }
    file.close();
    
    // Verify that the number of logged lines matches the number of messages
    RC_ASSERT(loggedLines.size() == messages.size());
    
    // Verify that each message appears in the log file in order
    for (size_t i = 0; i < messages.size(); ++i) {
        RC_ASSERT(loggedLines[i].find(messages[i]) != std::string::npos);
    }
    
    // Cleanup
    std::filesystem::remove_all(testDir);
}

