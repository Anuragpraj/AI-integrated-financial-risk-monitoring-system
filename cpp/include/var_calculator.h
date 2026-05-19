#pragma once
#include <vector>

// Value at Risk using Historical Simulation method.
// Used daily by banks: "max expected loss at X% confidence over 1 day"
class VaRCalculator {
public:
    void   addReturn(double daily_return);
    double calculate(double confidence = 0.95) const;
    double dollarVaR(double portfolio_value, double confidence = 0.95) const;
    int    dataPoints() const { return static_cast<int>(returns_.size()); }

private:
    std::vector<double> returns_;
};
