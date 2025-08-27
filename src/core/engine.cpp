#include "core/engine.hpp"
#include <iostream>
#include <exception>

namespace chatbot_engine::core {

ChatbotEngine::ChatbotEngine(const std::string& config_file_path) {
    loadConfigurationFromFile(config_file_path);
}

bool ChatbotEngine::loadConfigurationFromFile(const std::string& config_file_path) {
    try {
        auto config = config::SimpleJSON::parseFromFile(config_file_path);
        last_config_path_ = config_file_path;
        
        // Configure enhanced features from engine settings
        if (config.hasKey("engine")) {
            auto engine_config = config.getObject("engine");
            
            // Configure classification method
            std::string method = engine_config.getString("classification_method", "hybrid");
            if (method == "keyword") {
                classifier_.setClassificationMethod(nlp::IntentClassifier::KEYWORD_MATCHING);
            } else if (method == "statistical") {
                classifier_.setClassificationMethod(nlp::IntentClassifier::STATISTICAL_BAYES);
            } else if (method == "heuristic") {
                classifier_.setClassificationMethod(nlp::IntentClassifier::HEURISTIC_RULES);
            } else {
                classifier_.setClassificationMethod(nlp::IntentClassifier::HYBRID_APPROACH);
            }
            
            // Configure NLP processor
            bool use_advanced_nlp = engine_config.getString("use_advanced_nlp", "true") == "true";
            bool use_stemming = engine_config.getString("use_stemming", "true") == "true";
            classifier_.configureNLP(use_advanced_nlp, use_stemming);
            
            // Configure thresholds
            std::string threshold_str = engine_config.getString("unknown_threshold", "0.2");
            classifier_.setUnknownThreshold(std::stod(threshold_str));
            
            // Load debug configuration
            show_debug_info_ = engine_config.getString("show_debug_info", "false") == "true";
            show_processing_time_ = engine_config.getString("show_processing_time", "false") == "true";
        }
        
        // Load intents
        classifier_.loadFromConfig(config.getObject("intents"));
        
        // Load FSM
        fsm_context_.loadConfiguration(config);
        
        initialized_ = true;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to load configuration from file: " << config_file_path 
                  << ". Error: " << e.what() << std::endl;
        return false;
    }
}

bool ChatbotEngine::loadConfiguration(const std::string& config_content) {
    try {
        // Parse configuration (uses default for MVP)
        config::SimpleJSON::Object config = parseConfiguration(config_content);
        
        // Configure enhanced features from engine settings
        if (config.hasKey("engine")) {
            auto engine_config = config.getObject("engine");
            
            // Configure classification method
            std::string method = engine_config.getString("classification_method", "hybrid");
            if (method == "keyword") {
                classifier_.setClassificationMethod(nlp::IntentClassifier::KEYWORD_MATCHING);
            } else if (method == "statistical") {
                classifier_.setClassificationMethod(nlp::IntentClassifier::STATISTICAL_BAYES);
            } else if (method == "heuristic") {
                classifier_.setClassificationMethod(nlp::IntentClassifier::HEURISTIC_RULES);
            } else {
                classifier_.setClassificationMethod(nlp::IntentClassifier::HYBRID_APPROACH);
            }
            
            // Configure NLP processor
            bool use_advanced_nlp = engine_config.getString("use_advanced_nlp", "true") == "true";
            bool use_stemming = engine_config.getString("use_stemming", "true") == "true";
            classifier_.configureNLP(use_advanced_nlp, use_stemming);
            
            // Configure thresholds
            std::string threshold_str = engine_config.getString("unknown_threshold", "0.2");
            classifier_.setUnknownThreshold(std::stod(threshold_str));
            
            // Load debug configuration
            show_debug_info_ = engine_config.getString("show_debug_info", "false") == "true";
            show_processing_time_ = engine_config.getString("show_processing_time", "false") == "true";
        }
        
        // Load intents
        classifier_.loadFromConfig(config.getObject("intents"));
        
        // Load FSM
        fsm_context_.loadConfiguration(config);
        
        initialized_ = true;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Configuration loading error: " << e.what() << std::endl;
        return false;
    }
}

Response ChatbotEngine::processInput(const std::string& user_input) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Enhanced classification with NLP
    auto classification = classifier_.classify(user_input);
    
    // Process through FSM
    std::string response_text = fsm_context_.processInput(classification.intent, classification.matched_entities);
    std::string current_state = fsm_context_.getCurrentState();
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto processing_time = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    
    Response response;
    response.text = response_text;
    response.intent = classification.intent;
    response.confidence = classification.confidence;
    response.current_state = current_state;
    response.processing_time = processing_time;
    response.nlp_keywords = classification.nlp_analysis.keywords;
    response.sentiment_score = classification.nlp_analysis.sentiment_score;
    
    return response;
}

void ChatbotEngine::printSystemInfo() {
    // Load system info from configuration
    auto config = parseConfiguration("");
    
    std::string system_name = "FSM Chatbot";
    std::string system_version = "v2.0";
    std::string system_description = "NLP Processing, JSON Configuration, Enhanced Intent Classification";
    
    if (config.hasKey("chatbot_metadata")) {
        auto metadata = config.getObject("chatbot_metadata");
        system_name = metadata.getString("name", system_name);
        system_version = metadata.getString("version", system_version);
        system_description = metadata.getString("description", system_description);
    }
    
    std::cout << "\n=== " << system_name << " " << system_version << " ===\n";
    std::cout << "Features: " << system_description << "\n";
    std::cout << "Current State: " << fsm_context_.getCurrentState() << "\n";
    std::cout << "Type your message to begin interaction\n\n";
}

config::SimpleJSON::Object ChatbotEngine::parseConfiguration(const std::string& config_content) {
    // Try to load from JSON file first
    if (config_content.empty()) {
        // Load from default config file
        return config::SimpleJSON::parseFromFile("config/default_config.json");
    } else {
        // Parse from provided string content
        return config::SimpleJSON::parseFromString(config_content);
    }
}

void ChatbotEngine::setupDefaultConfiguration(config::SimpleJSON::Object& config) {
    // This method is now only used as fallback
    // The actual configuration comes from parseConfiguration()
    config = config::SimpleJSON::createDefault();
}

} // namespace chatbot_engine::core
