#pragma once

#include "utils/types.hpp"
#include "nlp/processor.hpp"
#include "config/json_parser.hpp"
#include <regex>
#include <unordered_map>
#include <set>

namespace chatbot_engine::nlp {

// Enhanced Intent Classification with Multiple Methods
class IntentClassifier {
public:
    enum ClassificationMethod {
        KEYWORD_MATCHING,
        STATISTICAL_BAYES,
        HEURISTIC_RULES,
        HYBRID_APPROACH
    };
    
    struct Intent {
        std::string name;
        std::vector<std::string> keywords;
        std::vector<std::regex> patterns;
        std::vector<std::string> training_examples;
        std::unordered_map<std::string, double> feature_weights;
        double confidence_threshold = 0.3;
        int priority = 0; // Higher priority intents are preferred in ties
        
        // Statistical features
        std::unordered_map<std::string, double> word_probabilities;
        std::unordered_map<std::string, double> bigram_probabilities;
        double prior_probability = 0.0;
    };
    
    struct ClassificationScore {
        std::string intent_name;
        double confidence;
        double keyword_score;
        double pattern_score;
        double statistical_score;
        double heuristic_score;
        std::vector<std::string> matched_features;
    };

private:
    std::vector<Intent> intents_;
    NLPProcessor nlp_processor_;
    ClassificationMethod method_ = HYBRID_APPROACH;
    
    // Statistical classification data
    std::unordered_map<std::string, double> vocabulary_counts_;
    std::unordered_map<std::string, std::unordered_map<std::string, double>> word_intent_counts_;
    double total_training_examples_ = 0.0;
    
    // Heuristic rules
    std::vector<std::pair<std::function<bool(const NLPResult&)>, std::string>> heuristic_rules_;
    
    // Configuration
    bool use_stemming_ = true;
    bool use_context_awareness_ = true;
    double unknown_threshold_ = 0.2;
    
public:
    IntentClassifier();
    void loadFromConfig(const config::SimpleJSON::Object& config);
    Classification classify(const std::string& input);
    
    // Configuration methods for enhanced features
    void setClassificationMethod(ClassificationMethod method) { method_ = method; }
    void configureNLP(bool use_advanced, bool use_stemming);
    void setUnknownThreshold(double threshold) { unknown_threshold_ = threshold; }
    void addTrainingExample(const std::string& intent, const std::string& example);
    void trainStatisticalModel();
    
    // Access to NLP processor for configuration
    NLPProcessor& getNLPProcessor() { return nlp_processor_; }
    
    // Advanced classification methods
    ClassificationScore classifyWithKeywords(const std::string& input, const NLPResult& nlp_result);
    ClassificationScore classifyWithStatistics(const std::string& input, const NLPResult& nlp_result);
    ClassificationScore classifyWithHeuristics(const std::string& input, const NLPResult& nlp_result);
    ClassificationScore classifyHybrid(const std::string& input, const NLPResult& nlp_result);
    
private:
    // Statistical methods
    double calculateNaiveBayesScore(const Intent& intent, const std::vector<std::string>& words);
    double calculateTFIDFScore(const Intent& intent, const std::vector<std::string>& words);
    std::vector<std::string> extractNGrams(const std::vector<std::string>& words, int n);
    
    // Heuristic methods
    void initializeHeuristicRules();
    double applyHeuristicRules(const NLPResult& nlp_result);
    double calculateContextualScore(const Intent& intent, const NLPResult& nlp_result);
    
    // Utility methods
    std::vector<std::string> getSimilarIntents(const std::string& input);
    
    // Feature extraction
    std::unordered_map<std::string, double> extractFeatures(const std::string& input, const NLPResult& nlp_result);
    double calculateFeatureScore(const Intent& intent, const std::unordered_map<std::string, double>& features);
};

} // namespace chatbot_engine::nlp
