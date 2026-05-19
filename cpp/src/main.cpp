#include <iostream>
#include <thread>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <random>
#include <ctime>

#include "transaction_parser.h"
#include "var_calculator.h"
#include "compliance_engine.h"
#include "ai_bridge.h"
#include "websocket_server.h"
#include "database.h"

static const double PORTFOLIO_VALUE = 5'000'000.0;

std::string buildJSON(const Transaction& tx, const AIResult& ai,
                      double var_pct, double var_dollar,
                      const std::vector<ComplianceAlert>& alerts,
                      long long tx_count)
{
    std::ostringstream j;
    j << std::fixed << std::setprecision(4);
    j << "{"
      << "\"tx_id\":\""       << tx.id            << "\","
      << "\"symbol\":\""      << tx.symbol         << "\","
      << "\"price\":"         << tx.price          << ","
      << "\"quantity\":"      << tx.quantity       << ","
      << "\"side\":\""        << tx.side           << "\","
      << "\"value\":"         << tx.value          << ","
      << "\"anomaly_score\":" << ai.anomaly_score  << ","
      << "\"is_anomaly\":"    << (ai.is_anomaly ? "true" : "false") << ","
      << "\"sentiment\":"     << ai.sentiment_score << ","
      << "\"explanation\":\"" << ai.explanation    << "\","
      << "\"var_pct\":"       << var_pct           << ","
      << "\"var_dollar\":"    << var_dollar         << ","
      << "\"tx_count\":"      << tx_count          << ","
      << "\"alerts\":[";

    for (size_t i = 0; i < alerts.size(); ++i) {
        j << "{\"rule\":\""     << alerts[i].rule     << "\","
          << "\"severity\":\"" << alerts[i].severity << "\"}";
        if (i + 1 < alerts.size()) j << ",";
    }

    j << "],\"timestamp\":" << std::time(nullptr) << "}";
    return j.str();
}

int main() {
    std::cout << "=== AI Financial Risk Monitor (C++ Engine) ===\n";

    WebSocketServer ws(9001);
    Database        db("../data/risk_monitor.db");
    VaRCalculator   var_calc;
    ComplianceEngine compliance;
    AIBridge        ai("http://localhost:5001");

    if (!ai.isServerReachable())
        std::cout << "[WARN] Python AI server not reachable.\n"
                  << "       Start: cd ai && python api/server.py\n";

    // Seed VaR with 1 year of synthetic historical returns
    std::default_random_engine rng(42);
    std::normal_distribution<double> ret(0.001, 0.02);
    for (int i = 0; i < 250; ++i) var_calc.addReturn(ret(rng));

    ws.start();

    int broadcast_counter = 0;
    TransactionParser parser(4);

    parser.loadAndProcess("../data/sample_transactions.csv",
        [&](const Transaction& tx) {

            AIResult ai_result   = ai.analyzeTransaction(tx);
            var_calc.addReturn((tx.side == "BUY" ? 1.0 : -1.0) * 0.001);
            double var_pct    = var_calc.calculate(0.95);
            double var_dollar = var_calc.dollarVaR(PORTFOLIO_VALUE);
            auto   alerts     = compliance.check(tx, PORTFOLIO_VALUE);

            db.insertTransaction(tx, ai_result.anomaly_score);
            for (const auto& a : alerts) db.insertAlert(a);

            if (++broadcast_counter % 5 == 0) {
                db.insertVaR(var_pct, PORTFOLIO_VALUE);
                ws.broadcast(buildJSON(tx, ai_result, var_pct, var_dollar,
                                       alerts, parser.processedCount()));
            }

            if (ai_result.is_anomaly)
                std::cout << "[ANOMALY] " << tx.id << " " << tx.symbol
                          << " score=" << ai_result.anomaly_score
                          << (ai_result.explanation.empty() ? "" : "\n  LLM: " + ai_result.explanation)
                          << "\n";

            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    );

    std::cout << "\n=== Done ===\n"
              << "Processed:  " << parser.processedCount() << " transactions\n"
              << "VaR (95%):  " << std::fixed << std::setprecision(2)
              << var_calc.calculate() * 100 << "% = $" << var_calc.dollarVaR(PORTFOLIO_VALUE) << "\n"
              << "Alerts:     " << compliance.allAlerts().size() << "\n";

    std::cout << "WebSocket still live. Ctrl+C to exit.\n";
    while (true) std::this_thread::sleep_for(std::chrono::seconds(1));
    return 0;
}
