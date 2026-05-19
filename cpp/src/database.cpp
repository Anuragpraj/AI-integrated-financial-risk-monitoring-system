#include "database.h"
#include <iostream>

Database::Database(const std::string& db_path) {
    if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "[DB] Open failed: " << sqlite3_errmsg(db_) << "\n";
        db_ = nullptr;
        return;
    }
    initSchema();
    std::cout << "[DB] SQLite ready: " << db_path << "\n";
}

Database::~Database() { if (db_) sqlite3_close(db_); }

void Database::initSchema() {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS transactions("
        "  id TEXT PRIMARY KEY, symbol TEXT, price REAL, quantity INTEGER,"
        "  side TEXT, value REAL, anomaly_score REAL, timestamp INTEGER);"
        "CREATE TABLE IF NOT EXISTS compliance_alerts("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  tx_id TEXT, rule TEXT, description TEXT, severity TEXT, ts INTEGER);"
        "CREATE TABLE IF NOT EXISTS var_history("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  var_value REAL, portfolio_value REAL, ts INTEGER);";
    char* err = nullptr;
    if (sqlite3_exec(db_, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "[DB] Schema error: " << err << "\n";
        sqlite3_free(err);
    }
}

void Database::insertTransaction(const Transaction& tx, double anomaly_score) {
    if (!db_) return;
    sqlite3_stmt* s;
    sqlite3_prepare_v2(db_,
        "INSERT OR REPLACE INTO transactions(id,symbol,price,quantity,side,value,anomaly_score,timestamp)"
        " VALUES(?,?,?,?,?,?,?,?);", -1, &s, nullptr);
    sqlite3_bind_text  (s,1,tx.id.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text  (s,2,tx.symbol.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_double(s,3,tx.price);
    sqlite3_bind_int   (s,4,tx.quantity);
    sqlite3_bind_text  (s,5,tx.side.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_double(s,6,tx.value);
    sqlite3_bind_double(s,7,anomaly_score);
    sqlite3_bind_int64 (s,8,tx.timestamp);
    sqlite3_step(s); sqlite3_finalize(s);
}

void Database::insertAlert(const ComplianceAlert& alert) {
    if (!db_) return;
    sqlite3_stmt* s;
    sqlite3_prepare_v2(db_,
        "INSERT INTO compliance_alerts(tx_id,rule,description,severity,ts)"
        " VALUES(?,?,?,?,strftime('%s','now'));", -1, &s, nullptr);
    sqlite3_bind_text(s,1,alert.tx_id.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(s,2,alert.rule.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(s,3,alert.description.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(s,4,alert.severity.c_str(),-1,SQLITE_STATIC);
    sqlite3_step(s); sqlite3_finalize(s);
}

void Database::insertVaR(double var_value, double portfolio_value) {
    if (!db_) return;
    sqlite3_stmt* s;
    sqlite3_prepare_v2(db_,
        "INSERT INTO var_history(var_value,portfolio_value,ts)"
        " VALUES(?,?,strftime('%s','now'));", -1, &s, nullptr);
    sqlite3_bind_double(s,1,var_value);
    sqlite3_bind_double(s,2,portfolio_value);
    sqlite3_step(s); sqlite3_finalize(s);
}
