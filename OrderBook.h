#pragma once
#include "types.h"
#include <vector>
#include <map>
#include <list>
#include <unordered_map>

struct PriceLevel
{
    double price;
    std::list<Order> orders;
    int agg_qty() const
    {
        int s = 0;
        for (auto &o : orders)
            s += o.quantity;
        return s;
    }
};

struct OrderLocation
{
    Side side;
    double price;
    std::list<Order>::iterator it;
};

class OrderBook
{
public:
    OrderBook() = default;
    ~OrderBook() = default;

    void add_limit(const Order &order);
    void add_market(const Order &order);
    void cancel(const std::string &order_id);
    void print_book() const;
    void print_trades() const;

private:
    std::map<double, PriceLevel, std::greater<double>> bids; // best bid first
    std::map<double, PriceLevel> asks;

    std::unordered_map<std::string, OrderLocation> order_index;

    std::vector<Trade> trades;

    void match_limit_buy(Order order);
    void match_limit_sell(Order order);
    void match_market_buy(Order order);
    void match_market_sell(Order order);
};