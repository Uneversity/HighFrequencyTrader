#include <iostream>
#include <string>
#include "orderbook.hpp"

// Prices are integer ticks: 10050 means $100.50
static void print_top(const OrderBook& book, const char* label) {
    auto bid = book.best_bid();
    auto ask = book.best_ask();
    std::cout << label << "\n"
              << "  best bid: " << (bid ? std::to_string(*bid) : "none") << "\n"
              << "  best ask: " << (ask ? std::to_string(*ask) : "none") << "\n";
    if (bid && ask)
        std::cout << "  spread:   " << *ask - *bid << " ticks\n";
    std::cout << "\n";
}

int main() {
    OrderBook book;

    // The example from the project overview
    book.add({1, true,  10000, 50});   // buy  50 @ 100.00
    book.add({2, true,  10050, 20});   // buy  20 @ 100.50
    book.add({3, true,  10050, 10});   // buy  10 @ 100.50 (queued behind order 2)
    book.add({4, false, 10100, 30});   // sell 30 @ 101.00
    print_top(book, "After adding 4 orders:");

    book.cancel(2);
    print_top(book, "After cancelling order 2 (order 3 still at 10050):");

    book.cancel(3);
    print_top(book, "After cancelling order 3 (level 10050 removed):");

    std::cout << "Cancel unknown id 99 -> "
              << (book.cancel(99) ? "true" : "false") << "\n";
    return 0;
}