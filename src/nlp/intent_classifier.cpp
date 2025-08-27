#include "nlp/intent_classifier.hpp"
#include "utils/logger.hpp"
#include <algorithm>
#include <iostream>
#include <cmath>
#include <numeric>

namespace chatbot_engine::nlp {

IntentClassifier::IntentClassifier() {
    initializeHeuristicRules();
    LOG_DEBUG("Advanced Intent Classifier initialized");
}

void IntentClassifier::loadFromConfig(const config::SimpleJSON::Object& config) {
    for (const auto& intent_name : config.getKeys()) {
        auto intent_config = config.getObject(intent_name);
        
        Intent intent;
        intent.name = intent_name;
        intent.keywords = intent_config.getArray("keywords");
        
        std::string threshold_str = intent_config.getString("confidence_threshold", "0.3");
        intent.confidence_threshold = std::stod(threshold_str);
        
        // Load priority (higher values = higher priority)
        intent.priority = std::stoi(intent_config.getString("priority", "0"));
        
        // Load regex patterns
        auto pattern_strings = intent_config.getArray("patterns");
        for (const auto& pattern_str : pattern_strings) {
            try {
                intent.patterns.emplace_back(pattern_str, std::regex_constants::icase);
            } catch (const std::regex_error& e) {
                std::cerr << "Invalid regex pattern: " << pattern_str << std::endl;
            }
        }
        
        // Load training examples if available
        if (intent_config.hasKey("training_examples")) {
            intent.training_examples = intent_config.getArray("training_examples");
        }
        
        intents_.push_back(intent);
    }
    
    // Train statistical model if we have training examples
    trainStatisticalModel();
}

void IntentClassifier::configureNLP(bool use_advanced, bool use_stemming) {
    // Configure the NLP processor with enhanced settings
    nlp_processor_.setUseAdvancedTokenization(use_advanced);
    nlp_processor_.setUseStemming(use_stemming);
    
    // Update internal flags
    use_stemming_ = use_stemming;
    
    LOG_INFO("Configured NLP: Advanced=" + std::string(use_advanced ? "true" : "false") + 
             ", Stemming=" + std::string(use_stemming ? "true" : "false"));
}

Classification IntentClassifier::classify(const std::string& input) {
    // Process with NLP first
    auto nlp_result = nlp_processor_.process(input);
    
    ClassificationScore best_score;
    
    // Apply the selected classification method
    switch (method_) {
        case KEYWORD_MATCHING:
            best_score = classifyWithKeywords(input, nlp_result);
            break;
        case STATISTICAL_BAYES:
            best_score = classifyWithStatistics(input, nlp_result);
            break;
        case HEURISTIC_RULES:
            best_score = classifyWithHeuristics(input, nlp_result);
            break;
        case HYBRID_APPROACH:
        default:
            best_score = classifyHybrid(input, nlp_result);
            break;
    }
    
    // Create final classification result
    Classification result;
    result.intent = best_score.confidence >= unknown_threshold_ ? best_score.intent_name : "unknown";
    result.confidence = best_score.confidence;
    result.matched_entities = best_score.matched_features;
    result.nlp_analysis = nlp_result;
    
    LOG_DEBUG("Classified '" + input + "' as '" + result.intent + "' with confidence " + std::to_string(result.confidence));
    
    return result;
}

// Advanced Classification Methods
IntentClassifier::ClassificationScore IntentClassifier::classifyWithKeywords(const std::string& input, const NLPResult& nlp_result) {
    ClassificationScore best_score{"unknown", 0.0, 0.0, 0.0, 0.0, 0.0, {}};
    
    for (const auto& intent : intents_) {
        double keyword_score = 0.0;
        double pattern_score = 0.0;
        std::vector<std::string> matched_features;
        
        // Simple, direct keyword matching for maximum reliability
        std::string lower_input = input;
        std::transform(lower_input.begin(), lower_input.end(), lower_input.begin(), ::tolower);
        
        for (const auto& keyword : intent.keywords) {
            std::string lower_keyword = keyword;
            std::transform(lower_keyword.begin(), lower_keyword.end(), lower_keyword.begin(), ::tolower);
            
            if (lower_input.find(lower_keyword) != std::string::npos) {
                keyword_score += 0.8;  // Higher score for direct matches
                matched_features.push_back(keyword);
            }
        }
        
        // Pattern matching
        for (const auto& pattern : intent.patterns) {
            if (std::regex_search(input, pattern)) {
                pattern_score += 0.5;
                std::smatch matches;
                if (std::regex_search(input, matches, pattern)) {
                    for (size_t i = 1; i < matches.size(); ++i) {
                        if (matches[i].matched) {
                            matched_features.push_back(matches[i].str());
                        }
                    }
                }
            }
        }
        
        double total_score = std::min(1.0, keyword_score + pattern_score);
        
        if (total_score > best_score.confidence && total_score >= intent.confidence_threshold) {
            best_score.intent_name = intent.name;
            best_score.confidence = total_score;
            best_score.keyword_score = keyword_score;
            best_score.pattern_score = pattern_score;
            best_score.matched_features = matched_features;
        }
    }
    
    return best_score;
}

IntentClassifier::ClassificationScore IntentClassifier::classifyWithStatistics(const std::string& input, const NLPResult& nlp_result) {
    ClassificationScore best_score{"unknown", 0.0, 0.0, 0.0, 0.0, 0.0, {}};
    
    std::vector<std::string> words;
    for (const auto& token : nlp_result.tokens) {
        if (!token.is_stop_word) {
            words.push_back(use_stemming_ ? token.lemma : token.text);
        }
    }
    
    for (const auto& intent : intents_) {
        double bayes_score = calculateNaiveBayesScore(intent, words);
        double tfidf_score = calculateTFIDFScore(intent, words);
        double statistical_score = (bayes_score + tfidf_score) / 2.0;
        
        if (statistical_score > best_score.confidence && statistical_score >= intent.confidence_threshold) {
            best_score.intent_name = intent.name;
            best_score.confidence = statistical_score;
            best_score.statistical_score = statistical_score;
            best_score.matched_features = words;
        }
    }
    
    return best_score;
}

IntentClassifier::ClassificationScore IntentClassifier::classifyWithHeuristics(const std::string& input, const NLPResult& nlp_result) {
    ClassificationScore best_score{"unknown", 0.0, 0.0, 0.0, 0.0, 0.0, {}};
    
    // Apply heuristic rules
    double heuristic_base_score = applyHeuristicRules(nlp_result);
    
    for (const auto& intent : intents_) {
        double contextual_score = calculateContextualScore(intent, nlp_result);
        double priority_bonus = intent.priority * 0.01; // Small priority boost for tiebreaking
        double heuristic_score = std::min(1.0, heuristic_base_score + contextual_score + priority_bonus);
        
        if (heuristic_score > best_score.confidence && heuristic_score >= intent.confidence_threshold) {
            best_score.intent_name = intent.name;
            best_score.confidence = heuristic_score;
            best_score.heuristic_score = heuristic_score;
        }
    }
    
    return best_score;
}

IntentClassifier::ClassificationScore IntentClassifier::classifyHybrid(const std::string& input, const NLPResult& nlp_result) {
    // Get scores from all methods
    auto keyword_result = classifyWithKeywords(input, nlp_result);
    auto statistical_result = classifyWithStatistics(input, nlp_result);
    auto heuristic_result = classifyWithHeuristics(input, nlp_result);
    
    ClassificationScore best_score{"unknown", 0.0, 0.0, 0.0, 0.0, 0.0, {}};
    
    // Combine scores from different methods
    std::unordered_map<std::string, ClassificationScore> combined_scores;
    
    // Process keyword results
    if (keyword_result.confidence > 0) {
        combined_scores[keyword_result.intent_name] = keyword_result;
    }
    
    // Add/combine statistical results
    if (statistical_result.confidence > 0) {
        if (combined_scores.find(statistical_result.intent_name) != combined_scores.end()) {
            auto& existing = combined_scores[statistical_result.intent_name];
            existing.statistical_score = statistical_result.statistical_score;
            existing.confidence = (existing.confidence + statistical_result.confidence) / 2.0;
        } else {
            combined_scores[statistical_result.intent_name] = statistical_result;
        }
    }
    
    // Add/combine heuristic results
    if (heuristic_result.confidence > 0) {
        if (combined_scores.find(heuristic_result.intent_name) != combined_scores.end()) {
            auto& existing = combined_scores[heuristic_result.intent_name];
            existing.heuristic_score = heuristic_result.heuristic_score;
            existing.confidence = (existing.confidence * 0.6) + (heuristic_result.confidence * 0.4);
        } else {
            combined_scores[heuristic_result.intent_name] = heuristic_result;
        }
    }
    
    // Find the best combined score
    for (const auto& pair : combined_scores) {
        const auto& score = pair.second;
        if (score.confidence > best_score.confidence) {
            best_score = score;
        }
    }
    
    return best_score;
}

// Statistical Methods Implementation
double IntentClassifier::calculateNaiveBayesScore(const Intent& intent, const std::vector<std::string>& words) {
    if (intent.word_probabilities.empty()) {
        return 0.0; // No training data
    }
    
    double log_probability = std::log(intent.prior_probability);
    
    for (const auto& word : words) {
        auto it = intent.word_probabilities.find(word);
        double word_prob = it != intent.word_probabilities.end() ? it->second : 1e-6; // Smoothing
        log_probability += std::log(word_prob);
    }
    
    // Convert back from log space and normalize
    return std::exp(log_probability);
}

double IntentClassifier::calculateTFIDFScore(const Intent& intent, const std::vector<std::string>& words) {
    double score = 0.0;
    
    for (const auto& word : words) {
        // Term frequency in input
        double tf = std::count(words.begin(), words.end(), word) / static_cast<double>(words.size());
        
        // Inverse document frequency
        auto vocab_it = vocabulary_counts_.find(word);
        if (vocab_it != vocabulary_counts_.end()) {
            double idf = std::log(total_training_examples_ / vocab_it->second);
            score += tf * idf;
        }
    }
    
    return std::min(1.0, score / words.size()); // Normalize
}

// Heuristic Methods Implementation
void IntentClassifier::initializeHeuristicRules() {
    // All heuristic rules now handled via JSON configuration - no hardcoded rules
    // This keeps the system domain-agnostic and configurable
}

double IntentClassifier::applyHeuristicRules(const NLPResult& nlp_result) {
    for (const auto& rule : heuristic_rules_) {
        if (rule.first(nlp_result)) {
            return 0.8; // High confidence for heuristic matches
        }
    }
    return 0.0;
}

double IntentClassifier::calculateContextualScore(const Intent& intent, const NLPResult& nlp_result) {
    double score = 0.0;
    
    // Boost score based on POS tags
    for (const auto& token : nlp_result.tokens) {
        if (token.pos_tag == "VB" || token.pos_tag == "VBG") { // Verbs
            score += 0.1;
        }
        if (token.pos_tag == "NN" || token.pos_tag == "NNP") { // Nouns
            score += 0.05;
        }
    }
    
    // Sentiment consideration
    if (nlp_result.sentiment_score > 0.1) {
        score += 0.1; // Positive sentiment boost
    }
    
    return std::min(0.5, score); // Cap contextual score
}

// Utility Methods Implementation - All intent recognition now handled via JSON configuration

void IntentClassifier::trainStatisticalModel() {
    if (intents_.empty()) return;
    
    // Calculate prior probabilities and word frequencies
    total_training_examples_ = 0.0;
    
    for (auto& intent : intents_) {
        if (intent.training_examples.empty()) continue;
        
        total_training_examples_ += intent.training_examples.size();
        intent.prior_probability = intent.training_examples.size();
        
        // Process training examples
        std::unordered_map<std::string, int> word_counts;
        int total_words = 0;
        
        for (const auto& example : intent.training_examples) {
            auto nlp_result = nlp_processor_.process(example);
            for (const auto& token : nlp_result.tokens) {
                if (!token.is_stop_word) {
                    std::string word = use_stemming_ ? token.lemma : token.text;
                    word_counts[word]++;
                    vocabulary_counts_[word]++;
                    total_words++;
                }
            }
        }
        
        // Calculate word probabilities for this intent
        for (const auto& pair : word_counts) {
            intent.word_probabilities[pair.first] = static_cast<double>(pair.second) / total_words;
        }
    }
    
    // Normalize prior probabilities
    for (auto& intent : intents_) {
        intent.prior_probability /= total_training_examples_;
    }
    
    LOG_INFO("Statistical model trained with " + std::to_string(total_training_examples_) + " examples");
}

void IntentClassifier::addTrainingExample(const std::string& intent_name, const std::string& example) {
    for (auto& intent : intents_) {
        if (intent.name == intent_name) {
            intent.training_examples.push_back(example);
            break;
        }
    }
}

} // namespace chatbot_engine::nlp
