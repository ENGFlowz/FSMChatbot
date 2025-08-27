#pragma once

#include <string>
#include <vector>
#include <map>

namespace chatbot_engine::config {

// Simplified JSON parser for configuration loading
class SimpleJSON {
public:
    class Object {
    private:
        std::map<std::string, std::string> strings_;
        std::map<std::string, std::vector<std::string>> arrays_;
        std::map<std::string, Object> objects_;
        
    public:
        void setString(const std::string& key, const std::string& value);
        void setArray(const std::string& key, const std::vector<std::string>& value);
        void setObject(const std::string& key, const Object& value);
        
        std::string getString(const std::string& key, const std::string& defaultVal = "") const;
        std::vector<std::string> getArray(const std::string& key) const;
        Object getObject(const std::string& key) const;
        
        bool hasKey(const std::string& key) const;
        std::vector<std::string> getKeys() const;
    };
    
    static Object parseFromString(const std::string& json_content);
    static Object parseFromFile(const std::string& filename);
    static Object createDefault();
    
private:
    // JSON parsing helper methods
    static Object parseJsonObject(const std::string& json_str);
    static std::string removeWhitespace(const std::string& str);
    static size_t findStringEnd(const std::string& str, size_t start);
    static size_t skipToChar(const std::string& str, size_t start, char target);
    static size_t parseValue(const std::string& str, size_t start, const std::string& key, Object& obj);
    static std::string unescapeString(const std::string& str);
};

} // namespace chatbot_engine::config
