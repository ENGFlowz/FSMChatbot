#pragma once

#include "utils/types.hpp"
#include "config/json_parser.hpp"
#include <regex>
#include <iostream>
#include <unordered_set>
#include <unordered_map>

namespace chatbot_engine::nlp {

// Enhanced NLP Processing Module with Advanced Features
class NLPProcessor {
public:
    NLPProcessor();
    NLPResult process(const std::string& text);
    
    // Configuration methods
    void setUseAdvancedTokenization(bool use_advanced) { use_advanced_tokenization_ = use_advanced; }
    void setUseStemming(bool use_stemming) { use_stemming_ = use_stemming; }
    void addCustomStopWords(const std::vector<std::string>& words);
    void addSynonyms(const std::string& word, const std::vector<std::string>& synonyms);
    
    // Entity extraction method
    std::vector<std::string> extractEntities(const std::string& text);
    
    // Keeping interface simple - removed experimental JSON loading methods
    
private:
    // Configuration flags
    bool use_advanced_tokenization_ = true;
    bool use_stemming_ = true;
    bool use_semantic_similarity_ = true;
    
    // Enhanced stop words with categories
    std::unordered_set<std::string> stop_words_;
    std::unordered_set<std::string> discourse_markers_;
    
    // Entity configuration (loaded from JSON)
    std::unordered_map<std::string, std::unordered_map<std::string, std::vector<std::string>>> entity_patterns_;
    std::unordered_set<std::string> filler_words_;
    
    // Enhanced POS tagging patterns with priority ordering
    std::vector<std::pair<std::regex, std::string>> pos_patterns_;
    
    // Enhanced lemmatization and stemming rules
    std::unordered_map<std::string, std::string> lemma_rules_;
    std::unordered_map<std::string, std::vector<std::string>> synonym_map_;
    
    // Contraction expansion rules
    std::unordered_map<std::string, std::string> contractions_;
    
    // Sentiment analysis lexicons
    std::unordered_map<std::string, double> sentiment_lexicon_;
    
    // Enhanced tokenization methods
    std::vector<std::string> tokenize(const std::string& text);
    std::vector<std::string> advancedTokenize(const std::string& text);
    std::string expandContractions(const std::string& text);
    std::string preprocessText(const std::string& text);
    
    // Enhanced POS tagging
    std::string getPOSTag(const std::string& word);
    std::string getAdvancedPOSTag(const std::string& word, const std::vector<std::string>& context);
    
    // Enhanced lemmatization and stemming
    std::string getLemma(const std::string& word);
    std::string stem(const std::string& word);
    std::string porterStem(const std::string& word);
    
    // Enhanced keyword extraction
    std::vector<std::string> extractKeywords(const std::vector<NLPResult::Token>& tokens);
    std::vector<std::string> extractNamedEntities(const std::vector<NLPResult::Token>& tokens);
    double calculateSemanticSimilarity(const std::string& word1, const std::string& word2);
    
    // Utility methods
    bool isStopWord(const std::string& word);
    bool isDiscourseMarker(const std::string& word);
    bool isFillerWord(const std::string& word);
    double calculateSentiment(const std::string& text);
    std::string toLowerCase(const std::string& text);
    
    // Initialization methods
    void initializeStopWords();
    void initializePOSPatterns();
    void initializeLemmaRules();
    void initializeContractions();
    void initializeSentimentLexicon();
};

} // namespace chatbot_engine::nlp
