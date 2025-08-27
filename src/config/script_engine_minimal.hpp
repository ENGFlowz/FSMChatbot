#pragma once

#include "core/state_machine.hpp"
#include <string>
#include <unordered_map>

namespace chatbot_engine::config {

// Minimal script engine that only handles basic variable substitution
class MinimalScriptEngine {
private:
    std::unordered_map<std::string, std::string> global_variables_;
    
public:
    MinimalScriptEngine() = default;
    
    // Basic variable operations
    void setGlobalVariable(const std::string& name, const std::string& value);
    std::string getGlobalVariable(const std::string& name, const std::string& default_value = "") const;
    
    // Simple template processing with {variable_name} substitution
    std::string processTemplate(const std::string& template_str, const core::DialogContext& context) const;
    
    // Check if a string contains script expressions
    static bool hasScriptExpressions(const std::string& text);
};

} // namespace chatbot_engine::config
