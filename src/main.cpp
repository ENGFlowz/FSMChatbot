#include "core/engine.hpp"
#include "utils/benchmark.hpp"
#include "utils/logger.hpp"
#include <iostream>
#include <string>
#include <iomanip>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace chatbot_engine;

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [config_file]\n";
    std::cout << "\nOptions:\n";
    std::cout << "  config_file    Path to JSON configuration file (optional)\n";
    std::cout << "                 Default: config/default_config.json\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << program_name << "                           # Use default CS tutor config\n";
    std::cout << "  " << program_name << " config/culinary.json      # Use culinary assistant config\n";
    std::cout << "  " << program_name << " config/customer_care.json # Use customer service config\n";
    std::cout << "  " << program_name << " --help                    # Show this help\n\n";
}

int main(int argc, char* argv[]) {
    // Handle command line arguments
    std::string config_file = "config/default_config.json"; // Default
    
    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            config_file = arg;
        }
    }
    
    // Enable UTF-8 console output for emoji support
#ifdef _WIN32
    // Set console code page to UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    
    // Initialize logging
    utils::Logger::getInstance().setLogLevel(utils::LogLevel::INFO);
    
    LOG_INFO("Starting FSM ChatBot Enhanced v3.0");
    std::cout << "Using configuration file: " << config_file << "\n";
    
    // Create engine and benchmark
    core::ChatbotEngine chatbot(config_file);
    utils::PerformanceBenchmark benchmark;
    
    std::cout << "Loading JSON-driven configuration with NLP processing...\n";
    if (!chatbot.loadConfiguration("")) {
        std::cerr << "Failed to load configuration!\n";
        return 1;
    }
    

    chatbot.printSystemInfo();
    
    std::string user_input;
    
    while (true) {
        std::cout << "You: ";
        std::getline(std::cin, user_input);
        
        if (user_input == "quit" || user_input == "exit") {
            LOG_INFO("User requested exit");
            break;
        }
        
        if (user_input.empty()) continue;
        
        LOG_DEBUG("Processing input: " + user_input);
        
        auto response = chatbot.processInput(user_input);
        benchmark.recordMetrics(response.processing_time, response.intent, response.confidence);
        
        // Show comprehensive debug information in one smart line
        if (chatbot.shouldShowDebugInfo()) {
            std::cout << "[DEBUG] Intent: " << response.intent 
                      << " | Confidence: " << std::fixed << std::setprecision(2) << response.confidence
                      << " | State: " << response.current_state;
            
            if (chatbot.shouldShowProcessingTime()) {
                std::cout << " | Processing: " << response.processing_time.count() << "us";
            }
            
            // Add keywords if available
            if (!response.nlp_keywords.empty()) {
                std::cout << " | Keywords: ";
                for (size_t i = 0; i < response.nlp_keywords.size(); ++i) {
                    if (i > 0) std::cout << ",";
                    std::cout << response.nlp_keywords[i];
                }
            }
            
            // Add sentiment if meaningful
            if (response.sentiment_score != 0.0) {
                std::cout << " | Sentiment: " << std::fixed << std::setprecision(1) << response.sentiment_score;
            }
            
            std::cout << "\n";
        }
        
        // Show bot response
        std::cout << "Bot: " << response.text << "\n\n";
        
        LOG_DEBUG("Response generated successfully");
    }
    
    benchmark.printDetailedStatistics();
    std::cout << "Thanks for using the Enhanced C++ FSM Chatbot MVP!\n";
    
    LOG_INFO("Chatbot engine shutdown complete");
    
    return 0;
}
