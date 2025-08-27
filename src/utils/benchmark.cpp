#include "utils/benchmark.hpp"
#include <algorithm>
#include <numeric>

namespace chatbot_engine::utils {

void PerformanceBenchmark::recordMetrics(std::chrono::microseconds time, const std::string& intent, double confidence) {
    response_times_.push_back(time);
    intent_distribution_.push_back(intent);
    confidence_scores_.push_back(confidence);
}

void PerformanceBenchmark::printDetailedStatistics() {
    if (response_times_.empty()) return;
    
    auto total = std::chrono::microseconds::zero();
    auto min_time = response_times_[0];
    auto max_time = response_times_[0];
    
    for (const auto& time : response_times_) {
        total += time;
        min_time = std::min(min_time, time);
        max_time = std::max(max_time, time);
    }
    
    auto avg_time = total / response_times_.size();
    
    // Calculate confidence statistics
    double avg_confidence = 0.0;
    if (!confidence_scores_.empty()) {
        avg_confidence = std::accumulate(confidence_scores_.begin(), confidence_scores_.end(), 0.0) / confidence_scores_.size();
    }
    
    std::cout << "\n=== Enhanced Performance Statistics ===\n";
    std::cout << "Total responses: " << response_times_.size() << "\n";
    std::cout << "Average response time: " << avg_time.count() << " μs\n";
    std::cout << "Min response time: " << min_time.count() << " μs\n";
    std::cout << "Max response time: " << max_time.count() << " μs\n";
    std::cout << "Average confidence: " << avg_confidence << "\n";
    std::cout << "NLP Processing: Enabled (tokenization, POS tagging, lemmatization)\n";
    std::cout << "Configuration: JSON-driven states and intents\n";
    std::cout << "======================================\n\n";
}

void PerformanceBenchmark::reset() {
    response_times_.clear();
    intent_distribution_.clear();
    confidence_scores_.clear();
}

} // namespace chatbot_engine::utils
