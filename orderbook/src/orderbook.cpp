#include "orderbook.hpp"
#include <iterator>
#include <algorithm>

bool OrderBook::add(const Order& o) {

    if (orders_.count(o.id)) return false;

    std::list<Order>::iterator it;

    if (o.is_buy) {
        auto& level = bids_[o.price];
        level.push_back(o);
        it = std::prev(level.end());
    } else {
        auto& level = asks_[o.price];
        level.push_back(o);
        it = std::prev(level.end());
    }

    orders_.emplace(o.id, Location{o.is_buy, o.price, it});
    return true;
}

bool OrderBook::cancel(uint64_t order_id) {
    auto found = orders_.find(order_id);
    if(found == orders_.end()) return false;

    const Location& loc = found->second;
    if(loc.is_buy) {
        auto level = bids_.find(loc.price);
        level->second.erase(loc.it);
        if (level->second.empty()) bids_.erase(level);
    }
    else {
        auto level = asks_.find(loc.price);
        level->second.erase(loc.it);
        if (level->second.empty()) asks_.erase(level);

    }
    orders_.erase(found);
    return true;
}

std::optional<int64_t> OrderBook::best_bid() const {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

std::optional<int64_t> OrderBook::best_ask() const {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

std::vector<Trade> OrderBook::submit(Order o) {
    std::vector<Trade> trades;
    if (o.qty == 0 || orders_.count(o.id)) return trades;   // reject BEFORE trading

    if (o.is_buy) {
        // Incoming BUY: trade against asks, cheapest first
        while (o.qty > 0 && !asks_.empty()) {
            auto level = asks_.begin();                 // lowest ask
            if (level->first > o.price) break;          // too expensive, stop
            auto& queue = level->second;
            Order& resting = queue.front();             // oldest at this price

            uint32_t fill = std::min(o.qty, resting.qty);
            trades.push_back({o.id, resting.id, resting.price, fill});
            o.qty       -= fill;
            resting.qty -= fill;

            if (resting.qty == 0) {
                orders_.erase(resting.id);              // must come before pop_front
                queue.pop_front();
                if (queue.empty()) asks_.erase(level);
            }
        }
    } else {
        // Incoming SELL: trade against bids, highest first
        while (o.qty > 0 && !bids_.empty()) {
            auto level = bids_.begin();                 // highest bid
            if (level->first < o.price) break;          // too cheap, stop
            auto& queue = level->second;
            Order& resting = queue.front();

            uint32_t fill = std::min(o.qty, resting.qty);
            trades.push_back({resting.id, o.id, resting.price, fill});
            o.qty       -= fill;
            resting.qty -= fill;

            if (resting.qty == 0) {
                orders_.erase(resting.id);
                queue.pop_front();
                if (queue.empty()) bids_.erase(level);
            }
        }
    }

    if (o.qty > 0) add(o);                              // leftover rests in the book
    return trades;
}