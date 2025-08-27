#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>

namespace chatbot_engine {

// Forward declarations
class ChatbotEngine;
class FSMContext;
class IntentClassifier;

// Core types
using StateId = std::string;
using IntentName = std::string;
using EntityValue = std::string;
using ConfidenceScore = double;
using Timestamp = std::chrono::time_point<std::chrono::high_resolution_clock>;

// NLP Result structure
struct NLPResult {
    struct Token {
        std::string text;
        std::string pos_tag;
        std::string lemma;
        bool is_stop_word;
    };
    
    std::vector<Token> tokens;
    std::vector<std::string> keywords;
    std::vector<std::string> entities;
    double sentiment_score;
};

// Intent Classification Result
struct Classification {
    std::string intent;
    double confidence;
    std::vector<std::string> matched_entities;
    NLPResult nlp_analysis;
};

// Engine Response
struct Response {
    std::string text;
    std::string intent;
    double confidence;
    std::string current_state;
    std::chrono::microseconds processing_time;
    std::vector<std::string> nlp_keywords;
    double sentiment_score;
};

} // namespace chatbot_engine
