
#pragma once

#include "utils/types.hpp"
#include <vector>
#include <iostream>

namespace chatbot_engine::utils {

// Enhanced Performance Benchmarking
class PerformanceBenchmark {
private:
    std::vector<std::chrono::microseconds> response_times_;
    std::vector<std::string> intent_distribution_;
    std::vector<double> confidence_scores_;
    
public:
    void recordMetrics(std::chrono::microseconds time, const std::string& intent, double confidence);
    void printDetailedStatistics();
    void reset();
    
    // Getters for analysis
    const std::vector<std::chrono::microseconds>& getResponseTimes() const { return response_times_; }
    const std::vector<std::string>& getIntentDistribution() const { return intent_distribution_; }
    const std::vector<double>& getConfidenceScores() const { return confidence_scores_; }
};

} // namespace chatbot_engine::utils
