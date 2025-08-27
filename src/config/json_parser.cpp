#include "config/json_parser.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iostream>

namespace chatbot_engine::config {

void SimpleJSON::Object::setString(const std::string& key, const std::string& value) {
    strings_[key] = value;
}

void SimpleJSON::Object::setArray(const std::string& key, const std::vector<std::string>& value) {
    arrays_[key] = value;
}

void SimpleJSON::Object::setObject(const std::string& key, const Object& value) {
    objects_[key] = value;
}

std::string SimpleJSON::Object::getString(const std::string& key, const std::string& defaultVal) const {
    auto it = strings_.find(key);
    return it != strings_.end() ? it->second : defaultVal;
}

std::vector<std::string> SimpleJSON::Object::getArray(const std::string& key) const {
    auto it = arrays_.find(key);
    return it != arrays_.end() ? it->second : std::vector<std::string>{};
}

SimpleJSON::Object SimpleJSON::Object::getObject(const std::string& key) const {
    auto it = objects_.find(key);
    return it != objects_.end() ? it->second : Object{};
}

bool SimpleJSON::Object::hasKey(const std::string& key) const {
    return strings_.count(key) || arrays_.count(key) || objects_.count(key);
}

std::vector<std::string> SimpleJSON::Object::getKeys() const {
    std::vector<std::string> keys;
    for (const auto& p : strings_) keys.push_back(p.first);
    for (const auto& p : arrays_) keys.push_back(p.first);
    for (const auto& p : objects_) keys.push_back(p.first);
    return keys;
}

SimpleJSON::Object SimpleJSON::parseFromString(const std::string& json_content) {
    if (json_content.empty()) {
        return createDefault();
    }
    
    try {
        return parseJsonObject(json_content);
    } catch (const std::exception& e) {
        std::cerr << "JSON parsing error: " << e.what() << ". Using default configuration." << std::endl;
        return createDefault();
    }
}

SimpleJSON::Object SimpleJSON::parseFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Could not open config file: " << filename << ". Using default configuration." << std::endl;
        return createDefault();
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    return parseFromString(buffer.str());
}

SimpleJSON::Object SimpleJSON::parseJsonObject(const std::string& json_str) {
    Object result;
    
    // Remove whitespace and find object boundaries
    std::string cleaned = removeWhitespace(json_str);
    if (cleaned.empty() || cleaned[0] != '{' || cleaned.back() != '}') {
        throw std::runtime_error("Invalid JSON object format");
    }
    
    // Remove outer braces
    cleaned = cleaned.substr(1, cleaned.length() - 2);
    
    size_t pos = 0;
    while (pos < cleaned.length()) {
        // Parse key
        auto keyEnd = findStringEnd(cleaned, pos);
        if (keyEnd == std::string::npos) break;
        
        std::string key = cleaned.substr(pos + 1, keyEnd - pos - 1);
        pos = keyEnd + 1;
        
        // Skip colon
        pos = skipToChar(cleaned, pos, ':');
        if (pos == std::string::npos) break;
        pos++;
        
        // Parse value
        pos = parseValue(cleaned, pos, key, result);
        
        // Skip comma
        pos = skipToChar(cleaned, pos, ',');
        if (pos != std::string::npos) pos++;
    }
    
    return result;
}

std::string SimpleJSON::removeWhitespace(const std::string& str) {
    std::string result;
    bool inString = false;
    bool escaped = false;
    
    for (char c : str) {
        if (escaped) {
            result += c;
            escaped = false;
            continue;
        }
        
        if (c == '\\' && inString) {
            escaped = true;
            result += c;
            continue;
        }
        
        if (c == '"') {
            inString = !inString;
            result += c;
            continue;
        }
        
        if (!inString && (c == ' ' || c == '\t' || c == '\n' || c == '\r')) {
            continue;
        }
        
        result += c;
    }
    
    return result;
}

size_t SimpleJSON::findStringEnd(const std::string& str, size_t start) {
    if (start >= str.length() || str[start] != '"') return std::string::npos;
    
    for (size_t i = start + 1; i < str.length(); ++i) {
        if (str[i] == '"' && (i == 0 || str[i-1] != '\\')) {
            return i;
        }
    }
    return std::string::npos;
}

size_t SimpleJSON::skipToChar(const std::string& str, size_t start, char target) {
    for (size_t i = start; i < str.length(); ++i) {
        if (str[i] == target) return i;
    }
    return std::string::npos;
}

size_t SimpleJSON::parseValue(const std::string& str, size_t start, const std::string& key, Object& obj) {
    if (start >= str.length()) return std::string::npos;
    
    char first = str[start];
    
    if (first == '"') {
        // String value
        auto end = findStringEnd(str, start);
        if (end == std::string::npos) return std::string::npos;
        
        std::string value = str.substr(start + 1, end - start - 1);
        obj.setString(key, unescapeString(value));
        return end + 1;
    }
    else if (first == '[') {
        // Array value
        std::vector<std::string> array;
        size_t pos = start + 1;
        
        while (pos < str.length() && str[pos] != ']') {
            if (str[pos] == '"') {
                auto end = findStringEnd(str, pos);
                if (end == std::string::npos) break;
                
                std::string item = str.substr(pos + 1, end - pos - 1);
                array.push_back(unescapeString(item));
                pos = end + 1;
            } else {
                pos++;
            }
            
            pos = skipToChar(str, pos, ',');
            if (pos != std::string::npos) pos++;
            else break;
        }
        
        obj.setArray(key, array);
        return skipToChar(str, start, ']') + 1;
    }
    else if (first == '{') {
        // Object value
        size_t braceCount = 1;
        size_t end = start + 1;
        
        while (end < str.length() && braceCount > 0) {
            if (str[end] == '{') braceCount++;
            else if (str[end] == '}') braceCount--;
            end++;
        }
        
        std::string objStr = str.substr(start, end - start);
        Object childObj = parseJsonObject(objStr);
        obj.setObject(key, childObj);
        return end;
    }
    else {
        // Number or boolean - treat as string for simplicity
        size_t end = start;
        while (end < str.length() && str[end] != ',' && str[end] != '}' && str[end] != ']') {
            end++;
        }
        
        std::string value = str.substr(start, end - start);
        obj.setString(key, value);
        return end;
    }
}

std::string SimpleJSON::unescapeString(const std::string& str) {
    std::string result;
    bool escaped = false;
    
    for (char c : str) {
        if (escaped) {
            switch (c) {
                case 'n': result += '\n'; break;
                case 't': result += '\t'; break;
                case 'r': result += '\r'; break;
                case '\\': result += '\\'; break;
                case '"': result += '"'; break;
                default: result += c; break;
            }
            escaped = false;
        } else if (c == '\\') {
            escaped = true;
        } else {
            result += c;
        }
    }
    
    return result;
}

SimpleJSON::Object SimpleJSON::createDefault() {
    Object config;
    config.setString("default_state", "Welcome");
    
    // Setup intents
    Object intents;
    
    Object greeting_intent;
    greeting_intent.setArray("keywords", {"hello", "hi", "hey", "good morning"});
    greeting_intent.setArray("patterns", {R"(\b(hello|hi|hey)\b)"});
    greeting_intent.setString("confidence_threshold", "0.3");
    intents.setObject("greeting", greeting_intent);
    
    Object start_learning_intent;
    start_learning_intent.setArray("keywords", {"start", "learn", "begin", "study"});
    start_learning_intent.setArray("patterns", {R"(start\s+learning|begin\s+study)"});
    start_learning_intent.setString("confidence_threshold", "0.4");
    intents.setObject("start_learning", start_learning_intent);
    
    Object select_topic_intent;
    select_topic_intent.setArray("keywords", {"sorting", "algorithm", "data", "structure", "oop"});
    select_topic_intent.setArray("patterns", {R"((sorting|algorithm|data|structure|oop))"});
    select_topic_intent.setString("confidence_threshold", "0.3");
    intents.setObject("select_topic", select_topic_intent);
    
    Object question_intent;
    question_intent.setArray("keywords", {"what", "how", "why", "explain", "tell me"});
    question_intent.setArray("patterns", {R"((what|how|why)\s+(?:is|are|does|do)\s+(.+))", R"(explain\s+(.+))"});
    question_intent.setString("confidence_threshold", "0.2");
    intents.setObject("question", question_intent);
    
    Object change_topic_intent;
    change_topic_intent.setArray("keywords", {"change", "different", "new topic", "another"});
    change_topic_intent.setArray("patterns", {R"(change\s+topic|new\s+topic)"});
    change_topic_intent.setString("confidence_threshold", "0.5");
    intents.setObject("change_topic", change_topic_intent);
    
    Object exit_intent;
    exit_intent.setArray("keywords", {"bye", "goodbye", "exit", "quit", "stop"});
    exit_intent.setArray("patterns", {R"(\b(bye|goodbye|exit|quit|stop)\b)"});
    exit_intent.setString("confidence_threshold", "0.6");
    intents.setObject("exit", exit_intent);
    
    config.setObject("intents", intents);
    
    // Setup states
    Object states;
    
    Object welcome_state;
    welcome_state.setString("type", "entry");
    Object welcome_responses;
    welcome_responses.setString("greeting", "Hello! I'm your CS tutor with enhanced NLP processing. Say 'start learning' to begin!");
    welcome_responses.setString("start_learning", "Great! Choose a topic: sorting algorithms, data structures, or OOP.");
    welcome_responses.setString("default", "Welcome! I'm here to help you learn Computer Science with advanced text analysis.");
    welcome_state.setObject("responses", welcome_responses);
    Object welcome_transitions;
    welcome_transitions.setString("start_learning", "TopicSelection");
    welcome_transitions.setString("greeting", "TopicSelection");
    welcome_state.setObject("transitions", welcome_transitions);
    states.setObject("Welcome", welcome_state);
    
    Object topic_state;
    topic_state.setString("type", "menu");
    Object topic_responses;
    topic_responses.setString("select_topic", "Excellent choice! Let's dive into {topic}. Here's what you should know: {answer}. Do you have any questions?");
    topic_responses.setString("exit", "Thanks for learning with me! Come back anytime to explore more CS topics.");
    topic_responses.setString("default", "Please choose a topic: sorting algorithms, data structures, or OOP. You can also say 'exit' to finish.");
    topic_state.setObject("responses", topic_responses);
    Object topic_transitions;
    topic_transitions.setString("select_topic", "Teaching");
    topic_transitions.setString("exit", "Welcome");
    topic_state.setObject("transitions", topic_transitions);
    states.setObject("TopicSelection", topic_state);
    
    Object teaching_state;
    teaching_state.setString("type", "interactive");
    Object teaching_responses;
    teaching_responses.setString("question", "That's a great question! Let me explain: {answer}. Does this help? Feel free to ask more questions or say 'change topic'.");
    teaching_responses.setString("change_topic", "Let's pick a new topic to explore!");
    teaching_responses.setString("default", "I'm here to answer your questions about this topic. Ask me anything, or say 'change topic' to study something else.");
    teaching_state.setObject("responses", teaching_responses);
    Object teaching_transitions;
    teaching_transitions.setString("change_topic", "TopicSelection");
    teaching_transitions.setString("new_topic", "TopicSelection");
    teaching_state.setObject("transitions", teaching_transitions);
    states.setObject("Teaching", teaching_state);
    
    config.setObject("states", states);
    
    // Setup knowledge base
    Object kb;
    kb.setString("sorting", "Sorting Algorithms: O(n²) Bubble Sort, O(n log n) Quick Sort, O(n log n) Merge Sort");
    kb.setString("algorithm", "Algorithms are step-by-step procedures for solving problems efficiently");
    kb.setString("data", "Data Structures: Arrays O(1) access, Lists O(n) search, Trees O(log n) balanced operations");
    kb.setString("structure", "Data structures organize and store data for efficient access and modification");
    kb.setString("oop", "OOP: Encapsulation, Inheritance, Polymorphism principles");
    kb.setString("complexity", "Time complexity measures how algorithm performance scales with input size. Big O notation describes worst-case scenarios.");
    kb.setString("recursion", "Recursion is when a function calls itself. It needs a base case to stop and a recursive case.");
    config.setObject("knowledge_base", kb);
    
    return config;
}

} // namespace chatbot_engine::config
