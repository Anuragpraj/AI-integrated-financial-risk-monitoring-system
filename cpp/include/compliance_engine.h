#pragma once
#include <string>
#include <vector>
#include <map>
#include <ctime>
#include "transaction.h"

struct ComplianceAlert {
    std::string rule;
    std::string description;
    std::string severity;   // HIGH | MEDIUM | LOW
    std::string tx_id;
};

// Checks each transaction against Basel III and Dodd-Frank rules.
class ComplianceEngine {
public:
    std::vector<ComplianceAlert> check(const Transaction& tx, double portfolio_value);
    const std::vector<ComplianceAlert>& allAlerts() const { return alerts_; }

private:
    ComplianceAlert checkLargeExposure(const Transaction& tx, double portfolio_value);
    ComplianceAlert checkPositionLimit(const Transaction& tx);
    ComplianceAlert checkVelocity(const Transaction& tx);

    std::vector<ComplianceAlert>                    alerts_;
    std::map<std::string, std::vector<std::time_t>> trade_times_;

    static constexpr double LARGE_EXPOSURE_THRESHOLD = 0.25;   // Basel III: 25% of capital
    static constexpr double MAX_SINGLE_TRADE_USD     = 1'000'000.0; // Dodd-Frank
    static constexpr int    MAX_TRADES_PER_MINUTE    = 10;
};
