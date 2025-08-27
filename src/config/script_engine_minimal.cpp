#include "config/script_engine_minimal.hpp"
#include "utils/logger.hpp"
#include <regex>

namespace chatbot_engine::config {

void MinimalScriptEngine::setGlobalVariable(const std::string& name, const std::string& value) {
    global_variables_[name] = value;
    LOG_DEBUG("Set global variable: " + name + " = " + value);
}

std::string MinimalScriptEngine::getGlobalVariable(const std::string& name, const std::string& default_value) const {
    auto it = global_variables_.find(name);
    return it != global_variables_.end() ? it->second : default_value;
}

std::string MinimalScriptEngine::processTemplate(const std::string& template_str, const core::DialogContext& context) const {
    std::string result = template_str;
    
    // Simple regex to find {variable_name} patterns
    std::regex var_regex(R"(\{([^}]+)\})");
    std::smatch match;
    
    // Replace variables from dialog context first, then global variables
    while (std::regex_search(result, match, var_regex)) {
        std::string var_name = match[1].str();
        std::string var_value;
        
        // Try dialog context first
        var_value = context.getVariable(var_name, "");
        
        // Fall back to global variables
        if (var_value.empty()) {
            var_value = getGlobalVariable(var_name, "{" + var_name + "}");
        }
        
        result.replace(match.position(), match.length(), var_value);
    }
    
    return result;
}

bool MinimalScriptEngine::hasScriptExpressions(const std::string& text) {
    return text.find('{') != std::string::npos && text.find('}') != std::string::npos;
}

} // namespace chatbot_engine::config
