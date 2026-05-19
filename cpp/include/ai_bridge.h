#pragma once
#include <string>
#include <vector>
#include "transaction.h"

struct AIResult {
    double      anomaly_score;    // 0.0 (normal) to 1.0 (anomalous)
    bool        is_anomaly;
    double      sentiment_score;  // -1.0 (bearish) to +1.0 (bullish)
    std::string explanation;      // LLM plain-English reason (empty if normal)
};

// HTTP bridge: C++ engine calls Python Flask AI server.
// Keeps C++ fast — heavy ML stays in Python.
class AIBridge {
public:
    explicit AIBridge(const std::string& api_url = "http://localhost:5001");

    AIResult    analyzeTransaction(const Transaction& tx);
    double      getMarketSentiment();
    std::string explainRisk(const Transaction& tx, double var_pct,
                            double anomaly_score,
                            const std::vector<std::string>& alerts);
    bool        isServerReachable();

private:
    std::string performPost(const std::string& endpoint, const std::string& json_body);
    std::string base_url_;
};
