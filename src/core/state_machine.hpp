#pragma once

#include "utils/types.hpp"
#include "config/json_parser.hpp"
#include <map>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

namespace chatbot_engine::core {

// Enhanced Dialog Context with conversation memory
class DialogContext {
private:
    std::map<std::string, std::string> session_variables_;
    std::vector<std::string> conversation_history_;
    std::map<std::string, std::chrono::system_clock::time_point> timestamps_;
    std::string user_id_;
    
public:
    DialogContext(const std::string& user_id = "default") : user_id_(user_id) {}
    
    // Variable management
    void setVariable(const std::string& key, const std::string& value);
    std::string getVariable(const std::string& key, const std::string& default_value = "") const;
    bool hasVariable(const std::string& key) const;
    void clearVariable(const std::string& key);
    
    // Conversation history
    void addToHistory(const std::string& entry);
    std::vector<std::string> getHistory(size_t max_entries = 10) const;
    void clearHistory();
    
    // Timestamps for context-aware responses
    void updateTimestamp(const std::string& event);
    std::chrono::system_clock::time_point getTimestamp(const std::string& event) const;
    
    // User identification
    const std::string& getUserId() const { return user_id_; }
    void setUserId(const std::string& user_id) { user_id_ = user_id; }
};

// Enhanced State Definition with entry/exit actions
class StateDefinition {
public:
    std::string name;
    std::string type;
    std::map<std::string, std::string> responses;
    std::map<std::string, std::string> transitions;
    
    void loadFromConfig(const std::string& state_name, const config::SimpleJSON::Object& config);
    std::string generateResponse(const std::string& intent, const std::vector<std::string>& entities, 
                               const config::SimpleJSON::Object& knowledge_base, DialogContext& context);
    std::string getNextState(const std::string& intent);
    
    // Enhanced state actions
    void onEntry(DialogContext& context);
    void onExit(DialogContext& context);
    
private:
    std::string generateAnswer(const std::vector<std::string>& entities, 
                             const config::SimpleJSON::Object& knowledge_base);
    std::string processTemplate(const std::string& template_str, const std::vector<std::string>& entities, 
                               const DialogContext& context) const;
};

// Enhanced FSM Context with Dialog Management
class FSMContext {
private:
    std::map<std::string, StateDefinition> states_;
    std::string current_state_;
    std::string default_state_;
    DialogContext dialog_context_;
    config::SimpleJSON::Object knowledge_base_;
    
    // State history for navigation
    std::vector<std::string> state_history_;
    size_t max_history_size_ = 10;
    
public:
    FSMContext(const std::string& user_id = "default") : dialog_context_(user_id) {}
    
    void loadConfiguration(const config::SimpleJSON::Object& config);
    std::string processInput(const std::string& intent, const std::vector<std::string>& entities);
    std::string getCurrentState() const { return current_state_; }
    
    // Enhanced dialog context access
    DialogContext& getDialogContext() { return dialog_context_; }
    const DialogContext& getDialogContext() const { return dialog_context_; }
    
    // Navigation support
    bool goBack();
    void reset();
    
    // Legacy compatibility methods
    void setSessionData(const std::string& key, const std::string& value) {
        dialog_context_.setVariable(key, value);
    }
    
    std::string getSessionData(const std::string& key) const {
        return dialog_context_.getVariable(key);
    }
    
private:
    void transitionToState(const std::string& new_state);
    void addToHistory(const std::string& state);
};

} // namespace chatbot_engine::core
