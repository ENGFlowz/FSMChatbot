#include "nlp/processor.hpp"
#include "utils/logger.hpp"
#include "config/json_parser.hpp"
#include <algorithm>
#include <sstream>
#include <cctype>
#include <set>

namespace chatbot_engine::nlp {

NLPProcessor::NLPProcessor() {
    initializeStopWords();
    initializePOSPatterns();
    initializeLemmaRules();
    initializeContractions();
    initializeSentimentLexicon();
    LOG_DEBUG("Enhanced NLP Processor initialized");
}

NLPResult NLPProcessor::process(const std::string& text) {
    NLPResult result;
    result.sentiment_score = 0.0;
    
    // Preprocess text
    std::string processed_text = preprocessText(text);
    
    // Enhanced tokenization
    std::vector<std::string> raw_tokens;
    if (use_advanced_tokenization_) {
        raw_tokens = advancedTokenize(processed_text);
    } else {
        raw_tokens = tokenize(processed_text);
    }
    
    // Process tokens with context awareness
    for (size_t i = 0; i < raw_tokens.size(); ++i) {
        const std::string& token_text = raw_tokens[i];
        NLPResult::Token token;
        token.text = token_text;
        
        // Enhanced POS tagging with context
        std::vector<std::string> context;
        if (i > 0) context.push_back(raw_tokens[i-1]);
        if (i < raw_tokens.size() - 1) context.push_back(raw_tokens[i+1]);
        
        token.pos_tag = getAdvancedPOSTag(token_text, context);
        token.lemma = getLemma(token_text);
        token.is_stop_word = isStopWord(token_text);
        
        result.tokens.push_back(token);
    }
    
    // Enhanced keyword extraction
    result.keywords = extractKeywords(result.tokens);
    
    // Enhanced named entity extraction
    result.entities = extractNamedEntities(result.tokens);
    
    // Enhanced sentiment analysis
    result.sentiment_score = calculateSentiment(processed_text);
    
    return result;
}

std::vector<std::string> NLPProcessor::tokenize(const std::string& text) {
    std::vector<std::string> tokens;
    std::regex word_regex(R"(\b\w+\b)");
    std::sregex_iterator iter(text.begin(), text.end(), word_regex);
    std::sregex_iterator end;
    
    for (; iter != end; ++iter) {
        std::string token = iter->str();
        std::transform(token.begin(), token.end(), token.begin(), ::tolower);
        tokens.push_back(token);
    }
    
    return tokens;
}

std::vector<std::string> NLPProcessor::advancedTokenize(const std::string& text) {
    std::vector<std::string> tokens;
    
    // Enhanced regex that handles contractions, hyphenated words, and punctuation
    std::regex token_regex(R"((?:\w+(?:'\w+)?(?:-\w+)*)|(?:[.!?;,]))");
    std::sregex_iterator iter(text.begin(), text.end(), token_regex);
    std::sregex_iterator end;
    
    for (; iter != end; ++iter) {
        std::string token = iter->str();
        
        // Handle punctuation separately
        if (token.length() == 1 && std::ispunct(token[0])) {
            tokens.push_back(token);
        } else {
            // Convert to lowercase for words
            std::transform(token.begin(), token.end(), token.begin(), ::tolower);
            tokens.push_back(token);
        }
    }
    
    return tokens;
}

std::string NLPProcessor::expandContractions(const std::string& text) {
    std::string result = text;
    
    for (const auto& contraction : contractions_) {
        std::regex pattern("\\b" + contraction.first + "\\b", std::regex_constants::icase);
        result = std::regex_replace(result, pattern, contraction.second);
    }
    
    return result;
}

std::string NLPProcessor::preprocessText(const std::string& text) {
    std::string result = text;
    
    // Expand contractions
    result = expandContractions(result);
    
    // Normalize whitespace
    result = std::regex_replace(result, std::regex("\\s+"), " ");
    
    // Trim leading/trailing whitespace
    result.erase(0, result.find_first_not_of(" \t\n\r"));
    result.erase(result.find_last_not_of(" \t\n\r") + 1);
    
    return result;
}

std::string NLPProcessor::getPOSTag(const std::string& word) {
    for (const auto& pattern : pos_patterns_) {
        if (std::regex_match(word, pattern.first)) {
            return pattern.second;
        }
    }
    return "NN"; // Default to noun
}

std::string NLPProcessor::getAdvancedPOSTag(const std::string& word, const std::vector<std::string>& context) {
    std::string lower_word = toLowerCase(word);
    
    // Check for specific word patterns with context
    if (lower_word == "can" || lower_word == "could" || lower_word == "should" || lower_word == "would") {
        return "MD"; // Modal verb
    }
    
    if (lower_word == "is" || lower_word == "are" || lower_word == "was" || lower_word == "were") {
        return "VBZ"; // Verb, 3rd person singular present
    }
    
    // Context-aware tagging
    if (!context.empty()) {
        std::string prev_word = context.size() > 0 ? toLowerCase(context[0]) : "";
        
        // Adjective after determiners
        if (prev_word == "the" || prev_word == "a" || prev_word == "an") {
            if (std::regex_match(lower_word, std::regex("\\w+ly"))) {
                return "RB"; // Adverb
            } else if (!isStopWord(lower_word)) {
                return "JJ"; // Adjective
            }
        }
    }
    
    // Fall back to basic POS tagging
    return getPOSTag(word);
}

std::string NLPProcessor::getLemma(const std::string& word) {
    auto it = lemma_rules_.find(word);
    return it != lemma_rules_.end() ? it->second : word;
}

bool NLPProcessor::isStopWord(const std::string& word) {
    return stop_words_.find(toLowerCase(word)) != stop_words_.end();
}

std::vector<std::string> NLPProcessor::extractKeywords(const std::vector<NLPResult::Token>& tokens) {
    std::vector<std::string> keywords;
    std::set<std::string> unique_keywords;
    
    for (const auto& token : tokens) {
        // Skip stop words, filler words, and short tokens
        if (!token.is_stop_word && !isFillerWord(token.text) && token.text.length() > 2) {
            // Prefer lemmatized form for keywords
            std::string keyword = use_stemming_ ? token.lemma : token.text;
            
            // Add if not already present
            if (unique_keywords.find(keyword) == unique_keywords.end()) {
                unique_keywords.insert(keyword);
                keywords.push_back(keyword);
            }
        }
    }
    
    return keywords;
}

std::vector<std::string> NLPProcessor::extractNamedEntities(const std::vector<NLPResult::Token>& tokens) {
    std::vector<std::string> entities;
    
    for (size_t i = 0; i < tokens.size(); ++i) {
        const auto& token = tokens[i];
        
        // Proper nouns are potential named entities
        if (token.pos_tag == "NNP") {
            std::string entity = token.text;
            
            // Check for multi-word entities (consecutive proper nouns)
            while (i + 1 < tokens.size() && tokens[i + 1].pos_tag == "NNP") {
                entity += " " + tokens[i + 1].text;
                ++i;
            }
            
            entities.push_back(entity);
        }
        
        // Technical terms and domain-specific entities
        else if (token.text.length() > 3 && !token.is_stop_word) {
            // Check if it's a technical term (contains specific patterns)
            if (std::regex_match(token.text, std::regex(".*(?:algorithm|sort|search|tree|graph|data).*"))) {
                entities.push_back(token.text);
            }
        }
    }
    
    return entities;
}

bool NLPProcessor::isFillerWord(const std::string& word) {
    return filler_words_.find(toLowerCase(word)) != filler_words_.end();
}

std::string NLPProcessor::toLowerCase(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

double NLPProcessor::calculateSentiment(const std::string& text) {
    std::vector<std::string> positive_words = {"good", "great", "excellent", "love", "like", "amazing", "wonderful"};
    std::vector<std::string> negative_words = {"bad", "terrible", "hate", "dislike", "awful", "horrible", "worst"};
    
    std::string lower_text = text;
    std::transform(lower_text.begin(), lower_text.end(), lower_text.begin(), ::tolower);
    
    double score = 0.0;
    for (const auto& word : positive_words) {
        if (lower_text.find(word) != std::string::npos) score += 0.1;
    }
    for (const auto& word : negative_words) {
        if (lower_text.find(word) != std::string::npos) score -= 0.1;
    }
    
    return 0.0; // Neutral sentiment for now
}

void NLPProcessor::initializeStopWords() {
    stop_words_ = {
        "the", "a", "an", "and", "or", "but", "in", "on", "at", "to", "for", 
        "of", "with", "by", "is", "are", "was", "were", "be", "been", "have", 
        "has", "had", "do", "does", "did", "will", "would", "could", "should",
        "i", "you", "he", "she", "it", "we", "they", "me", "him", "her", "us", "them",
        "my", "your", "his", "her", "its", "our", "their", "this", "that", "these", "those"
    };
    
    discourse_markers_ = {
        "however", "therefore", "moreover", "furthermore", "nevertheless", "consequently",
        "meanwhile", "otherwise", "thus", "hence", "accordingly", "likewise"
    };
    
    filler_words_ = {
        "um", "uh", "er", "ah", "like", "you know", "i mean", "sort of", "kind of"
    };
}

// Removed obsolete loadEntityConfiguration method - keeping codebase clean

std::vector<std::string> NLPProcessor::extractEntities(const std::string& text) {
    std::vector<std::string> entities;
    
    // Convert to lowercase for matching
    std::string lower_text = text;
    std::transform(lower_text.begin(), lower_text.end(), lower_text.begin(), ::tolower);
    
    // Extract entities based on JSON-configured patterns
    if (entity_patterns_.find("topics") != entity_patterns_.end()) {
        const auto& topic_patterns = entity_patterns_["topics"];
        
        for (const auto& topic : topic_patterns) {
            const std::string& topic_name = topic.first;
            const std::vector<std::string>& patterns = topic.second;
            
            for (const auto& pattern : patterns) {
                std::string lower_pattern = pattern;
                std::transform(lower_pattern.begin(), lower_pattern.end(), lower_pattern.begin(), ::tolower);
                
                if (lower_text.find(lower_pattern) != std::string::npos) {
                    entities.push_back(topic_name);
                    break; // Only add each topic once
                }
            }
        }
    }
    
    return entities;
}

void NLPProcessor::initializePOSPatterns() {
    pos_patterns_ = {
        {std::regex("\\b(?:can|could|should|would|may|might|must|shall|will)\\b", std::regex_constants::icase), "MD"},
        {std::regex("\\b(?:is|are|was|were|am|be|being|been)\\b", std::regex_constants::icase), "VBZ"},
        {std::regex("\\b\\w+ing\\b", std::regex_constants::icase), "VBG"},
        {std::regex("\\b\\w+ed\\b", std::regex_constants::icase), "VBD"},
        {std::regex("\\b\\w+ly\\b", std::regex_constants::icase), "RB"},
        {std::regex("\\b\\w+s\\b", std::regex_constants::icase), "NNS"},
        {std::regex("\\b[A-Z]\\w*\\b"), "NNP"},
        {std::regex("\\b\\w+\\b"), "NN"}
    };
}

// Removed experimental JSON loading methods - keeping system simple and working

void NLPProcessor::initializeLemmaRules() {
    // This method is now deprecated - lemma rules should be loaded from JSON config
    // Keeping minimal fallback rules in case JSON config is missing
    if (lemma_rules_.empty()) {
        lemma_rules_ = {
            {"running", "run"}, {"walking", "walk"}, {"talking", "talk"},
            {"better", "good"}, {"worse", "bad"}, {"faster", "fast"}
        };
    }
}

void NLPProcessor::initializeContractions() {
    contractions_ = {
        {"don't", "do not"}, {"won't", "will not"}, {"can't", "cannot"},
        {"shouldn't", "should not"}, {"wouldn't", "would not"}, {"couldn't", "could not"},
        {"isn't", "is not"}, {"aren't", "are not"}, {"wasn't", "was not"}, {"weren't", "were not"},
        {"haven't", "have not"}, {"hasn't", "has not"}, {"hadn't", "had not"},
        {"i'm", "i am"}, {"you're", "you are"}, {"he's", "he is"}, {"she's", "she is"},
        {"it's", "it is"}, {"we're", "we are"}, {"they're", "they are"},
        {"i'll", "i will"}, {"you'll", "you will"}, {"he'll", "he will"},
        {"i've", "i have"}, {"you've", "you have"}, {"we've", "we have"}
    };
}

void NLPProcessor::initializeSentimentLexicon() {
    sentiment_lexicon_ = {
        {"good", 0.7}, {"great", 0.8}, {"excellent", 0.9}, {"amazing", 0.9},
        {"bad", -0.7}, {"terrible", -0.8}, {"awful", -0.9}, {"horrible", -0.9},
        {"love", 0.8}, {"like", 0.5}, {"enjoy", 0.6}, {"prefer", 0.4},
        {"hate", -0.8}, {"dislike", -0.5}, {"annoying", -0.6}, {"frustrating", -0.7},
        {"happy", 0.7}, {"excited", 0.8}, {"pleased", 0.6}, {"satisfied", 0.5},
        {"sad", -0.6}, {"angry", -0.7}, {"upset", -0.6}, {"disappointed", -0.5}
    };
}

void NLPProcessor::addCustomStopWords(const std::vector<std::string>& words) {
    for (const auto& word : words) {
        stop_words_.insert(toLowerCase(word));
    }
}

void NLPProcessor::addSynonyms(const std::string& word, const std::vector<std::string>& synonyms) {
    synonym_map_[toLowerCase(word)] = synonyms;
}

} // namespace chatbot_engine::nlp
