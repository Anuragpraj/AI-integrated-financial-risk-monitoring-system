#include "compliance_engine.h"
#include <iostream>
#include <algorithm>

std::vector<ComplianceAlert> ComplianceEngine::check(const Transaction& tx, double portfolio_value) {
    std::vector<ComplianceAlert> triggered;

    auto a1 = checkLargeExposure(tx, portfolio_value);
    if (!a1.rule.empty()) { triggered.push_back(a1); alerts_.push_back(a1); }

    auto a2 = checkPositionLimit(tx);
    if (!a2.rule.empty()) { triggered.push_back(a2); alerts_.push_back(a2); }

    auto a3 = checkVelocity(tx);
    if (!a3.rule.empty()) { triggered.push_back(a3); alerts_.push_back(a3); }

    for (const auto& a : triggered)
        std::cout << "[COMPLIANCE " << a.severity << "] " << a.rule << ": " << a.description << "\n";

    return triggered;
}

ComplianceAlert ComplianceEngine::checkLargeExposure(const Transaction& tx, double portfolio_value) {
    if (portfolio_value <= 0) return {};
    double ratio = tx.value / portfolio_value;
    if (ratio > LARGE_EXPOSURE_THRESHOLD)
        return {"Basel III: Large Exposure Limit",
                tx.symbol + " = " + std::to_string((int)(ratio * 100)) + "% of portfolio (limit 25%)",
                "HIGH", tx.id};
    return {};
}

ComplianceAlert ComplianceEngine::checkPositionLimit(const Transaction& tx) {
    if (tx.value > MAX_SINGLE_TRADE_USD)
        return {"Dodd-Frank: Position Size Limit",
                tx.symbol + " trade $" + std::to_string((int)tx.value) + " exceeds $1M limit",
                "MEDIUM", tx.id};
    return {};
}

ComplianceAlert ComplianceEngine::checkVelocity(const Transaction& tx) {
    auto now = std::time(nullptr);
    auto& times = trade_times_[tx.symbol];
    times.push_back(now);
    times.erase(std::remove_if(times.begin(), times.end(),
        [now](std::time_t t){ return (now - t) > 60; }), times.end());
    if ((int)times.size() > MAX_TRADES_PER_MINUTE)
        return {"Dodd-Frank: Trade Velocity Breach",
                tx.symbol + " has " + std::to_string(times.size()) + " trades/min (limit 10)",
                "HIGH", tx.id};
    return {};
}
