#include "OrderBook.h"
#include <iostream>

void OrderBook::add_limit(const Order &order)
{
    if (order.side == Side::BUY)
        match_limit_buy(order);
    else
        match_limit_sell(order);
}

void OrderBook::add_market(const Order &order)
{
    if (order.side == Side::BUY)
        match_market_buy(order);
    else
        match_market_sell(order);
}

void OrderBook::cancel(const std::string &order_id)
{
}

void OrderBook::print_book() const
{
}

void OrderBook::print_trades() const
{
    for (auto &t : trades)
    {
        std::cout << t.buy_id << " <-> " << t.sell_id << " | "
                  << t.quantity << " @ " << t.price << "\n";
    }
}

void OrderBook::match_limit_buy(Order order) { /* implement later */ }
void OrderBook::match_limit_sell(Order order) { /* implement later */ }
void OrderBook::match_market_buy(Order order) { /* implement later */ }
void OrderBook::match_market_sell(Order order) { /* implement later */ }