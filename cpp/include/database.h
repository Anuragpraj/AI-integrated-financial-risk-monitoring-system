#pragma once
#include <string>
#include <sqlite3.h>
#include "transaction.h"
#include "compliance_engine.h"

// SQLite database — stores transactions, alerts, VaR history.
// Thread-safe: each call uses prepared statements.
class Database {
public:
    explicit Database(const std::string& db_path = "../data/risk_monitor.db");
    ~Database();

    void insertTransaction(const Transaction& tx, double anomaly_score);
    void insertAlert(const ComplianceAlert& alert);
    void insertVaR(double var_value, double portfolio_value);

private:
    void     initSchema();
    sqlite3* db_ = nullptr;
};
