#include "utils/logger.hpp"
#include <iomanip>
#include <sstream>

namespace chatbot_engine::utils {

std::unique_ptr<Logger> Logger::instance_ = nullptr;

Logger& Logger::getInstance() {
    if (!instance_) {
        instance_ = std::unique_ptr<Logger>(new Logger());
    }
    return *instance_;
}

bool Logger::openLogFile(const std::string& filename) {
    log_file_.open(filename, std::ios::app);
    return log_file_.is_open();
}

void Logger::closeLogFile() {
    if (log_file_.is_open()) {
        log_file_.close();
    }
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < current_level_) return;
    
    std::string timestamp = getCurrentTimestamp();
    std::string level_str = levelToString(level);
    std::string log_message = "[" + timestamp + "] [" + level_str + "] " + message;
    
    if (console_output_) {
        std::cout << log_message << std::endl;
    }
    
    if (log_file_.is_open()) {
        log_file_ << log_message << std::endl;
        log_file_.flush();
    }
}

std::string Logger::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARN";
        case LogLevel::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

} // namespace chatbot_engine::utils
