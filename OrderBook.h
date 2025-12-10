#pragma once
#include "types.h"
#include <vector>

class OrderBook
{
public:
    OrderBook() = default;
    ~OrderBook() = default;

    void add_limit(const Order &order) {}
    void add_market(const Order &order) {}
    void cancel(const std::string &order_id) {}
    void print_book() const {}
    void print_trades() const {}

private:
    std::vector<Trade> trades;
};