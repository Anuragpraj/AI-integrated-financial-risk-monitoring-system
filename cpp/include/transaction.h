#pragma once
#include <string>
#include <ctime>

struct Transaction {
    std::string id;
    std::string symbol;
    double      price;
    int         quantity;
    std::string side;       // "BUY" or "SELL"
    double      value;      // price * quantity
    std::time_t timestamp;
};
