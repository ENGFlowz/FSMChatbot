#include "core/state_machine.hpp"
#include "utils/logger.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>

namespace chatbot_engine::core {

// DialogContext Implementation
void DialogContext::setVariable(const std::string& key, const std::string& value) {
    session_variables_[key] = value;
    updateTimestamp("variable_" + key);
}

std::string DialogContext::getVariable(const std::string& key, const std::string& default_value) const {
    auto it = session_variables_.find(key);
    return it != session_variables_.end() ? it->second : default_value;
}

bool DialogContext::hasVariable(const std::string& key) const {
    return session_variables_.find(key) != session_variables_.end();
}

void DialogContext::clearVariable(const std::string& key) {
    session_variables_.erase(key);
}

void DialogContext::addToHistory(const std::string& entry) {
    conversation_history_.push_back(entry);
    if (conversation_history_.size() > 50) { // Keep last 50 entries
        conversation_history_.erase(conversation_history_.begin());
    }
    updateTimestamp("last_interaction");
}

std::vector<std::string> DialogContext::getHistory(size_t max_entries) const {
    if (conversation_history_.size() <= max_entries) {
        return conversation_history_;
    }
    return std::vector<std::string>(
        conversation_history_.end() - max_entries, 
        conversation_history_.end()
    );
}

void DialogContext::clearHistory() {
    conversation_history_.clear();
}

void DialogContext::updateTimestamp(const std::string& event) {
    timestamps_[event] = std::chrono::system_clock::now();
}

std::chrono::system_clock::time_point DialogContext::getTimestamp(const std::string& event) const {
    auto it = timestamps_.find(event);
    return it != timestamps_.end() ? it->second : std::chrono::system_clock::time_point{};
}

void StateDefinition::loadFromConfig(const std::string& state_name, const config::SimpleJSON::Object& config) {
    name = state_name;
    type = config.getString("type", "default");
    
    // Load responses
    auto response_keys = config.getObject("responses").getKeys();
    for (const auto& key : response_keys) {
        responses[key] = config.getObject("responses").getString(key);
    }
    
    // Load transitions
    auto transition_keys = config.getObject("transitions").getKeys();
    for (const auto& key : transition_keys) {
        transitions[key] = config.getObject("transitions").getString(key);
    }
}

std::string StateDefinition::generateResponse(const std::string& intent, const std::vector<std::string>& entities, 
                                            const config::SimpleJSON::Object& knowledge_base, DialogContext& context) {
    std::string response = responses.count(intent) ? responses[intent] : 
                          (responses.count("unknown") ? responses["default"] : "I'm not sure how to respond to that.");
    // Enhanced template processing
    response = processTemplate(response, entities, context);
    // Legacy template replacement for backward compatibility
    if (!entities.empty()) {
        size_t pos = response.find("{topic}");
        if (pos != std::string::npos) {
            response.replace(pos, 7, entities[0]);
        }
        
        pos = response.find("{answer}");
        if (pos != std::string::npos) {
            std::string answer = generateAnswer(entities, knowledge_base);
            response.replace(pos, 8, answer);
        }
    }
    
    return response;
}

std::string StateDefinition::getNextState(const std::string& intent) {
    return transitions.count(intent) ? transitions[intent] : "";
}

void StateDefinition::onEntry(DialogContext& context) {
    LOG_DEBUG("Entering state: " + name);
    context.updateTimestamp("state_entry_" + name);
}

void StateDefinition::onExit(DialogContext& context) {
    LOG_DEBUG("Exiting state: " + name);
    context.updateTimestamp("state_exit_" + name);
}

std::string StateDefinition::processTemplate(const std::string& template_str, const std::vector<std::string>& entities, 
                                           const DialogContext& context) const {
    std::string result = template_str;
    
    // Process context variables
    size_t start = 0;
    while ((start = result.find("{", start)) != std::string::npos) {
        size_t end = result.find("}", start);
        if (end != std::string::npos) {
            std::string var_name = result.substr(start + 1, end - start - 1);
            std::string var_value = context.getVariable(var_name, "{" + var_name + "}");
            result.replace(start, end - start + 1, var_value);
            start += var_value.length();
        } else {
            break;
        }
    }
    
    // Process entity placeholders
    if (!entities.empty()) {
        size_t pos = result.find("{entity}");
        if (pos != std::string::npos) {
            result.replace(pos, 8, entities[0]);
        }
    }
    
    return result;
}

std::string StateDefinition::generateAnswer(const std::vector<std::string>& entities, 
                                          const config::SimpleJSON::Object& knowledge_base) {
    if (entities.empty()) return "Could you be more specific about what you'd like to know?";
    
    // Convert all entities to lowercase for better matching
    std::vector<std::string> lower_entities;
    for (const auto& entity : entities) {
        std::string lower_entity = entity;
        std::transform(lower_entity.begin(), lower_entity.end(), lower_entity.begin(), ::tolower);
        lower_entities.push_back(lower_entity);
    }
    
    // Check knowledge base with improved matching logic
    auto kb_keys = knowledge_base.getKeys();
    
    // First pass: exact key matches
    for (const auto& key : kb_keys) {
        for (const auto& entity : lower_entities) {
            if (entity == key) {
                return knowledge_base.getString(key);
            }
        }
    }
    
    // Second pass: key contains entity or entity contains key
    for (const auto& key : kb_keys) {
        for (const auto& entity : lower_entities) {
            if (entity.find(key) != std::string::npos || key.find(entity) != std::string::npos) {
                return knowledge_base.getString(key);
            }
        }
    }
    
    // Fallback with dynamic message based on available knowledge base keys
    std::string available_topics = "I'd be happy to help with that topic! You can ask about: ";
    bool first = true;
    for (const auto& key : kb_keys) {
        if (!first) available_topics += ", ";
        available_topics += key;
        first = false;
    }
    return available_topics + ".";
}

void FSMContext::loadConfiguration(const config::SimpleJSON::Object& config) {
    // Load default state
    if (config.hasKey("engine")) {
        default_state_ = config.getObject("engine").getString("default_state", "Welcome");
    }
    
    // Load states
    if (config.hasKey("states")) {
        auto state_keys = config.getObject("states").getKeys();
        for (const auto& state_name : state_keys) {
            states_[state_name].loadFromConfig(state_name, config.getObject("states").getObject(state_name));
        }
    }
    
    // Set initial state
    current_state_ = default_state_;
    if (states_.find(current_state_) != states_.end()) {
        states_[current_state_].onEntry(dialog_context_);
    }
    
    // Load knowledge base
    if (config.hasKey("knowledge_base")) {
        knowledge_base_ = config.getObject("knowledge_base");
    }
}

std::string FSMContext::processInput(const std::string& intent, const std::vector<std::string>& entities) {
    if (states_.find(current_state_) == states_.end()) {
        return "Error: Invalid state '" + current_state_ + "'";
    }
    
    StateDefinition& current = states_[current_state_];
    
    // Add input to conversation history
    std::ostringstream history_entry;
    history_entry << "Intent: " << intent;
    if (!entities.empty()) {
        history_entry << " Entities: ";
        for (size_t i = 0; i < entities.size(); ++i) {
            if (i > 0) history_entry << ", ";
            history_entry << entities[i];
        }
    }
    dialog_context_.addToHistory(history_entry.str());
    
    // Check for state transition
    std::string next_state = current.getNextState(intent);
    if (!next_state.empty() && states_.find(next_state) != states_.end()) {
        transitionToState(next_state);
    }
    
    // Generate response
    std::string response = current.generateResponse(intent, entities, knowledge_base_, dialog_context_);
    
    // Add response to history
    dialog_context_.addToHistory("Bot: " + response);
    
    return response;
}

bool FSMContext::goBack() {
    if (state_history_.empty()) {
        return false;
    }
    
    std::string previous_state = state_history_.back();
    state_history_.pop_back();
    
    if (states_.find(previous_state) != states_.end()) {
        transitionToState(previous_state);
        return true;
    }
    
    return false;
}

void FSMContext::reset() {
    current_state_ = default_state_;
    dialog_context_.clearHistory();
    state_history_.clear();
    
    if (states_.find(current_state_) != states_.end()) {
        states_[current_state_].onEntry(dialog_context_);
    }
}

void FSMContext::transitionToState(const std::string& new_state) {
    if (new_state == current_state_) {
        return; // No transition needed
    }
    
    if (states_.find(new_state) == states_.end()) {
        LOG_ERROR("Cannot transition to invalid state: " + new_state);
        return;
    }
    
    // Exit current state
    if (states_.find(current_state_) != states_.end()) {
        states_[current_state_].onExit(dialog_context_);
    }
    
    // Add to history
    addToHistory(current_state_);
    
    // Change state
    current_state_ = new_state;
    
    // Enter new state
    states_[current_state_].onEntry(dialog_context_);
    
    // Removed noisy state transition log - not needed in clean output
}

void FSMContext::addToHistory(const std::string& state) {
    state_history_.push_back(state);
    if (state_history_.size() > max_history_size_) {
        state_history_.erase(state_history_.begin());
    }
}

} // namespace chatbot_engine::core
