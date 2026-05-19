#pragma once
#include <queue>
#include <mutex>
#include <thread>
#include <vector>
#include <functional>
#include <atomic>
#include <condition_variable>
#include "transaction.h"

// Multithreaded CSV parser — producer/consumer pattern.
// Main thread pushes raw CSV lines into queue.
// N worker threads pop, parse, and call the callback concurrently.
class TransactionParser {
public:
    using Callback = std::function<void(const Transaction&)>;

    explicit TransactionParser(int num_workers = 4);
    ~TransactionParser();

    void loadAndProcess(const std::string& csv_path, Callback on_transaction);
    long long processedCount() const { return processed_.load(); }

private:
    void        workerLoop(Callback cb);
    Transaction parseCSVLine(const std::string& line);

    std::queue<std::string>  queue_;
    std::mutex               queue_mutex_;
    std::condition_variable  queue_cv_;
    std::vector<std::thread> workers_;
    std::atomic<bool>        done_{false};
    std::atomic<long long>   processed_{0};
    int                      num_workers_;
};
