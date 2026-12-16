#pragma once
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <unordered_map>
#include <optional>
#include <vector>

struct Order {
    uint64_t id;
    bool is_buy;
    int64_t price;
    uint32_t qty;
};

struct Trade {
    uint64_t buy_id;
    uint64_t sell_id;
    int64_t price;
    uint32_t qty;

    bool operator==(const Trade&) const = default;
};

class OrderBook {
    public:
        bool add(const Order& o);
        bool cancel(uint64_t order_id);
        std::optional<int64_t> best_bid() const;
        std::optional<int64_t> best_ask() const;
        std::vector<Trade> submit(Order o);
    private:
        struct Location {
        bool is_buy;
        int64_t price;
        std::list<Order>::iterator it;

    };

    std::map<int64_t, std::list<Order>, std::greater<int64_t>> bids_;  // high -> low
    std::map<int64_t, std::list<Order>> asks_;                         // low -> high
    std::unordered_map<uint64_t, Location> orders_; 
};