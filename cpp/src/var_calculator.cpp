#include "var_calculator.h"
#include <algorithm>

void VaRCalculator::addReturn(double daily_return) {
    returns_.push_back(daily_return);
}

double VaRCalculator::calculate(double confidence) const {
    if (returns_.size() < 10) return 0.02; // default 2% until enough data

    // Historical simulation: sort returns ascending, pick (1-confidence) percentile
    std::vector<double> sorted = returns_;
    std::sort(sorted.begin(), sorted.end());
    int idx = std::max(0, (int)((1.0 - confidence) * (int)sorted.size()) - 1);
    return -sorted[idx]; // VaR is reported as positive loss
}

double VaRCalculator::dollarVaR(double portfolio_value, double confidence) const {
    return calculate(confidence) * portfolio_value;
}
