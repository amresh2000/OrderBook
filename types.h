#pragma once
#include <string>

enum class Side
{
    BUY,
    SELL
};
enum class OrderType
{
    LIMIT,
    MARKET
};

struct Order
{
    std::string id;
    Side side;
    OrderType type;
    double price; // relevant for LIMIT orders
    int quantity;
};

struct Trade
{
    std::string buy_id;
    std::string sell_id;
    double price;
    int quantity;
};