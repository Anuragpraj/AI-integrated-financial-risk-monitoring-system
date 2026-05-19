#include "transaction_parser.h"
#include <fstream>
#include <sstream>
#include <iostream>

TransactionParser::TransactionParser(int num_workers) : num_workers_(num_workers) {}

TransactionParser::~TransactionParser() {
    done_ = true;
    queue_cv_.notify_all();
    for (auto& t : workers_) if (t.joinable()) t.join();
}

void TransactionParser::loadAndProcess(const std::string& csv_path, Callback on_transaction) {
    // Launch worker threads first (they wait on condition variable)
    for (int i = 0; i < num_workers_; ++i)
        workers_.emplace_back(&TransactionParser::workerLoop, this, on_transaction);

    std::ifstream file(csv_path);
    if (!file.is_open()) {
        std::cerr << "[Parser] Cannot open: " << csv_path << "\n";
        done_ = true;
        queue_cv_.notify_all();
        return;
    }

    std::string line;
    std::getline(file, line); // skip header

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            queue_.push(line);
        }
        queue_cv_.notify_one();
    }

    done_ = true;
    queue_cv_.notify_all();
    for (auto& t : workers_) if (t.joinable()) t.join();
    workers_.clear();
    done_ = false;
}

void TransactionParser::workerLoop(Callback cb) {
    while (true) {
        std::string line;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            queue_cv_.wait(lock, [this] { return !queue_.empty() || done_.load(); });
            if (queue_.empty()) return;
            line = std::move(queue_.front());
            queue_.pop();
        }
        cb(parseCSVLine(line));
        ++processed_;
    }
}

Transaction TransactionParser::parseCSVLine(const std::string& line) {
    // Format: id,symbol,price,quantity,side,timestamp
    std::stringstream ss(line);
    std::string token;
    Transaction tx;
    std::getline(ss, tx.id,     ',');
    std::getline(ss, tx.symbol, ',');
    std::getline(ss, token,     ','); tx.price     = std::stod(token);
    std::getline(ss, token,     ','); tx.quantity  = std::stoi(token);
    std::getline(ss, tx.side,   ',');
    std::getline(ss, token,     ','); tx.timestamp = static_cast<std::time_t>(std::stoll(token));
    tx.value = tx.price * tx.quantity;
    return tx;
}
