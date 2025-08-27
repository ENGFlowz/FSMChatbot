#pragma once

#include "utils/types.hpp"
#include "nlp/intent_classifier.hpp"
#include "core/state_machine.hpp"
#include "config/json_parser.hpp"
#include "config/script_engine_minimal.hpp"
#include "utils/benchmark.hpp"

namespace chatbot_engine::core {

// Main Chatbot Engine with Configuration Loading
class ChatbotEngine {
private:
    nlp::IntentClassifier classifier_;
    FSMContext fsm_context_;
    config::MinimalScriptEngine script_engine_;
    bool initialized_ = false;
    std::string last_config_path_;
    
    // Debug configuration
    bool show_debug_info_ = false;
    bool show_processing_time_ = false;
    
public:
    ChatbotEngine() = default;
    ChatbotEngine(const std::string& config_file_path);
    ~ChatbotEngine() = default;
    
    bool loadConfiguration(const std::string& config_content = "");
    bool loadConfigurationFromFile(const std::string& config_file_path);
    Response processInput(const std::string& user_input);
    void printSystemInfo();
    
    bool isInitialized() const { return initialized_; }
    bool shouldShowDebugInfo() const { return show_debug_info_; }
    bool shouldShowProcessingTime() const { return show_processing_time_; }
    
private:
    config::SimpleJSON::Object parseConfiguration(const std::string& config_content);
    void setupDefaultConfiguration(config::SimpleJSON::Object& config);
};

} // namespace chatbot_engine::core
