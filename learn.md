Nice, this is the perfect chunk-sized project for you right now. Let’s turn Phase 1 into a **clear, step-by-step roadmap** you can actually follow.

I’ll structure it in _layers_ so you don’t drown in complexity.

---

## Step 0 – Define the _exact_ scope of Phase 1

Phase 1 should **not** try to be a real exchange. It should:

- Run as a single process, single thread.
- Read a list of orders (hardcoded in `main()` or from a file).
- Maintain an in-memory order book for:

  - LIMIT BUY / LIMIT SELL
  - MARKET BUY / MARKET SELL
  - CANCEL (by order id)

- Produce output:

  - Trades as they’re executed
  - Final book snapshot (best bid/ask, all levels).

We will **not** handle:

- Order modifications (replace).
- Advanced order types (FOK, IOC).
- Multiple symbols (just 1 symbol, e.g. “XYZ”).

---

## Step 1 – Set up the basic C++ project

1. Create a simple project layout:

   - `order_book/`

     - `main.cpp`
     - `OrderBook.h`
     - `OrderBook.cpp`
     - `types.h` (for enums/structs)

2. Build with:

   - `g++ -std=c++17 -O2 main.cpp OrderBook.cpp -o order_book`

Make sure you’re comfortable compiling and running a simple `hello world` before anything else.

---

## Step 2 – Design the basic data types (`types.h`)

You want clear, simple types. Start with:

```cpp
// types.h
#pragma once
#include <string>

enum class Side { Buy, Sell };
enum class OrderType { Limit, Market };

struct Order {
    std::string id;     // unique order id, e.g. "o1", "o2"
    Side side;          // Buy or Sell
    OrderType type;     // Limit or Market
    int quantity;       // number of shares
    int price;          // *ticks* for LIMIT orders; ignore for market orders
};

struct Trade {
    std::string buy_id;
    std::string sell_id;
    int price;          // execution price (ticks)
    int quantity;
};
```

Notes:

- Use **int** for price in ticks for now (e.g. 1050 means 10.50).
- Later in interviews you can say “in real implementations we’d avoid `double` for price because of precision issues”.

At this stage you’re **not coding logic yet**, just making sure your core types compile.

---

## Step 3 – Choose your order book data structures

Goal: **Price-time priority** per side.

We want:

- For **buys**: highest price first.
- For **sells**: lowest price first.
- Within a price level: FIFO (earliest order first).

A good simple structure:

```cpp
#include <map>
#include <list>

// For one side (buy or sell)
struct PriceLevel {
    int price;
    std::list<Order> orders;  // FIFO at this price
};

class OrderBook {
public:
    void add_limit(const Order& order);
    void add_market(const Order& order);
    void cancel(const std::string& order_id);

    void print_book() const;
    void print_trades() const;

private:
    // For BUY: highest price first -> use std::map with custom comparator OR std::map<int, ... , std::greater<int>>
    std::map<int, PriceLevel, std::greater<int>> bids;

    // For SELL: lowest price first
    std::map<int, PriceLevel> asks;

    // For cancels (Stage 1b): index order_id -> iterator into list
    // We'll add this later
};
```

**Roadmap tip**:
Implement **Phase 1 in two mini-stages**:

- **Stage 1a** – full matching logic, NO cancel support.
- **Stage 1b** – add `cancel()` with an index for order ids.

This keeps complexity manageable.

---

## Step 4 – Implement the constructor + helpers (skeleton)

In `OrderBook.h` / `OrderBook.cpp`, just create empty methods first.

```cpp
// OrderBook.h
#pragma once
#include "types.h"
#include <map>
#include <list>
#include <vector>
#include <functional>

struct PriceLevel {
    int price;
    std::list<Order> orders;
};

class OrderBook {
public:
    void add_limit(const Order& order);
    void add_market(const Order& order);
    void cancel(const std::string& order_id);  // implement later

    void print_book() const;
    void print_trades() const;

private:
    std::map<int, PriceLevel, std::greater<int>> bids;
    std::map<int, PriceLevel> asks;

    std::vector<Trade> trades;  // executed trades

    // helper methods
    void match_limit_buy(Order order);   // order is *mutable* copy
    void match_limit_sell(Order order);
    void match_market_buy(Order order);
    void match_market_sell(Order order);
};
```

In `OrderBook.cpp`, have **empty** bodies at first that just compile. This gives you a skeleton to fill in step by step.

---

## Step 5 – Implement core matching logic (no cancel yet)

### 5.1 Matching concept

General rule:

- A **BUY** matches against the **best ASK** (lowest sell price).
- A **SELL** matches against the **best BID** (highest buy price).
- For limit orders:

  - BUY order only matches sells with `sell_price <= buy_price`.
  - SELL order only matches buys with `buy_price >= sell_price`.

- When there is no more matchable volume, if it’s a **limit**:

  - Any remaining quantity becomes a **resting order** in the book.

### 5.2 Implement `add_limit`

In `add_limit`, branch by side:

```cpp
void OrderBook::add_limit(const Order& order) {
    if (order.side == Side::Buy) {
        match_limit_buy(order);
    } else {
        match_limit_sell(order);
    }
}
```

#### 5.2.1 `match_limit_buy`

Pseudocode:

1. Make a local copy `o = order` (so you can reduce its quantity).
2. While:

   - `o.quantity > 0`
   - exists at least one **ask** level
   - best ask price `<= o.price`:
   - Take the best ask level: `auto it = asks.begin();`
   - Within that level, process orders from `it->second.orders.begin()`:

     - Let `resting = *level_it`
     - `trade_qty = min(o.quantity, resting.quantity)`
     - Create a `Trade` and push to `trades`.
     - Subtract from both orders’ quantities.
     - If `resting.quantity` becomes 0 → erase from list.
     - If price level’s list becomes empty → erase price level.

3. If after the loop `o.quantity > 0`:

   - Insert `o` as a new resting order at its price level:

     - Find or create `bids[o.price]`
     - Push `o` to its `orders` list (back for FIFO).

You do **exactly symmetric logic** for `match_limit_sell` but matching against `bids`.

### 5.3 Implement `add_market`

Market orders ignore price limit; they match at the best available price until their quantity is filled or the book is empty.

`add_market`:

```cpp
void OrderBook::add_market(const Order& order) {
    if (order.side == Side::Buy) {
        match_market_buy(order);
    } else {
        match_market_sell(order);
    }
}
```

`match_market_buy` is similar to `match_limit_buy` but the condition is just:

- While `o.quantity > 0` and `asks` is not empty.

`match_market_sell` similarly uses `bids`.

Market orders **never rest** in the book; any unfilled quantity is just discarded.

---

## Step 6 – Implement `print_book()` and `print_trades()`

These functions make your life easier for debugging and also look nice in an interview.

### 6.1 `print_trades()`

Something like:

```cpp
#include <iostream>

void OrderBook::print_trades() const {
    std::cout << "Executed trades:\n";
    for (const auto& t : trades) {
        std::cout << "  " << t.buy_id << " <-> " << t.sell_id
                  << " | qty=" << t.quantity
                  << " @ " << t.price << "\n";
    }
}
```

### 6.2 `print_book()`

Print from best bids and best asks:

```cpp
void OrderBook::print_book() const {
    std::cout << "Order Book:\n";

    std::cout << " Asks:\n";
    for (const auto& [price, level] : asks) {
        int total_qty = 0;
        for (const auto& o : level.orders) total_qty += o.quantity;
        std::cout << "  " << price << " x " << total_qty << "\n";
    }

    std::cout << " Bids:\n";
    for (const auto& [price, level] : bids) {
        int total_qty = 0;
        for (const auto& o : level.orders) total_qty += o.quantity;
        std::cout << "  " << price << " x " << total_qty << "\n";
    }
}
```

This gives you a quick visual to verify matching.

---

## Step 7 – Build a simple test harness in `main.cpp`

For Phase 1, you don’t need GoogleTest or anything fancy yet. Just hardcode sequences and eyeball results.

Example:

```cpp
#include "OrderBook.h"
#include <iostream>

int main() {
    OrderBook ob;

    Order o1{"o1", Side::Buy, OrderType::Limit, 100, 1000}; // 10.00
    Order o2{"o2", Side::Sell, OrderType::Limit, 50,  995}; // 9.95
    Order o3{"o3", Side::Sell, OrderType::Limit, 60, 1000}; // 10.00
    Order o4{"o4", Side::Buy, OrderType::Market, 70, 0};    // price ignored

    ob.add_limit(o1);
    ob.add_limit(o2);
    ob.add_limit(o3);
    ob.add_market(o4);

    ob.print_trades();
    ob.print_book();

    return 0;
}
```

You can then manually reason: what trades _should_ happen? Does your output match?

---

## Step 8 – Test specific scenarios (mini “unit tests”)

Create multiple functions or sections in `main.cpp` like `test_market_buy_against_multiple_levels()`, etc.

Key scenarios:

1. **Market buy vs multiple ask levels**

   - Asks:

     - 9.90 x 50 (`o1`)
     - 10.00 x 100 (`o2`)

   - Market buy 120:

     - Should consume 50 @ 9.90 and 70 @ 10.00.
     - Remaining 30 on `o2` in the book.

2. **Limit buy that partially crosses then rests**

   - Asks:

     - 10.00 x 50

   - Limit buy 100 @ 10.00:

     - Trade 50 @ 10.00
     - Remaining 50 rests as bid @ 10.00.

3. **Market order when book empty**

   - Market buy 100 with no asks:

     - No trades
     - Nothing added to book.

4. **Basic sell side symmetry**

   - Mirror of the above for SELLs.

For each scenario:

- Clear comment: what you expect.
- Run, check `print_trades` and `print_book`.
- Fix bugs until all match your expectations.

---

## Step 9 – Add `cancel()` (Stage 1b – optional but valuable)

Once matching works, you can add `cancel(order_id)`.

To do that cleanly:

1. Add an index in `OrderBook`:

```cpp
#include <unordered_map>

struct OrderLocation {
    Side side;
    int price;
    std::list<Order>::iterator it;
};

class OrderBook {
    // ...
    std::unordered_map<std::string, OrderLocation> order_index;
};
```

2. Whenever you **add** a resting order to a price level’s list, you:

   - Get the iterator returned by `orders.insert` or `orders.push_back`.
   - Store it in `order_index[order.id] = {side, price, iterator}`.

3. In `cancel(order_id)`:

   - Look up `order_index`.
   - If found:

     - If `side == Buy` → go to `bids[price]`
     - Else → `asks[price]`
     - Erase that iterator from the list.
     - If the list becomes empty → erase the price level.
     - Erase from `order_index`.

4. Test cancels:

   - Add two orders at same price, cancel the first; verify FIFO and remaining volumes.
   - Cancel an order that **does not exist**; make sure you handle it gracefully (no crash).

---

## Step 10 – Clean up + documentation for interview use

Finally, make your code “interview story ready”:

- Add a `README.md` summarizing:

  - Data structures used (map + list + index).
  - Price-time priority.
  - Supported operations (limit, market, cancel).
  - Example run and sample output.

- Add a small comment at the top of `OrderBook.h` describing design choices.
- Maybe add a function in `main.cpp` to run a **scripted scenario** you can walk an interviewer through.

---

If you want, next step I can:

- Take one of the key functions (e.g. `match_limit_buy`) and write **full, readable C++** with comments so you have a concrete template to follow.
