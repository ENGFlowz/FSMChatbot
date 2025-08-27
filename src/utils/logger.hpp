#pragma once

#include <string>
#include <iostream>
#include <fstream>
#include <chrono>
#include <memory>

namespace chatbot_engine::utils {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARNING = 2,
    ERROR = 3
};

class Logger {
private:
    static std::unique_ptr<Logger> instance_;
    LogLevel current_level_ = LogLevel::INFO;
    std::ofstream log_file_;
    bool console_output_ = true;
    
public:
    static Logger& getInstance();
    
    void setLogLevel(LogLevel level) { current_level_ = level; }
    void setConsoleOutput(bool enabled) { console_output_ = enabled; }
    bool openLogFile(const std::string& filename);
    void closeLogFile();
    
    void log(LogLevel level, const std::string& message);
    
    // Convenience methods
    void debug(const std::string& message) { log(LogLevel::DEBUG, message); }
    void info(const std::string& message) { log(LogLevel::INFO, message); }
    void warning(const std::string& message) { log(LogLevel::WARNING, message); }
    void error(const std::string& message) { log(LogLevel::ERROR, message); }
    
private:
    Logger() = default;
    std::string getCurrentTimestamp();
    std::string levelToString(LogLevel level);
};

// Convenience macros
#define LOG_DEBUG(msg) chatbot_engine::utils::Logger::getInstance().debug(msg)
#define LOG_INFO(msg) chatbot_engine::utils::Logger::getInstance().info(msg)
#define LOG_WARNING(msg) chatbot_engine::utils::Logger::getInstance().warning(msg)
#define LOG_ERROR(msg) chatbot_engine::utils::Logger::getInstance().error(msg)

} // namespace chatbot_engine::utils
