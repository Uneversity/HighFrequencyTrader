#include <gtest/gtest.h>
#include "orderbook.hpp"

// Trade fields: {buy_id, sell_id, price, qty}

TEST(MatchingTest, NoCrossRests) {
    OrderBook book;
    book.add({1, false, 10100, 30});
    auto trades = book.submit({2, true, 10000, 20});   // bid below the ask
    EXPECT_TRUE(trades.empty());
    EXPECT_EQ(book.best_bid(), 10000);
    EXPECT_EQ(book.best_ask(), 10100);
}

TEST(MatchingTest, ExactFillEmptiesBothSides) {
    OrderBook book;
    book.add({1, false, 10100, 30});
    auto trades = book.submit({2, true, 10100, 30});
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], (Trade{2, 1, 10100, 30}));
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(MatchingTest, IncomingLargerRestsRemainder) {
    OrderBook book;
    book.add({1, false, 10100, 30});
    auto trades = book.submit({2, true, 10100, 50});
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].qty, 30u);
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_EQ(book.best_bid(), 10100);                  // 20 left over, now resting
    EXPECT_TRUE(book.cancel(2));                        // and it is a real, cancellable order
}

TEST(MatchingTest, RestingLargerKeepsRemainder) {
    OrderBook book;
    book.add({1, false, 10100, 50});
    book.submit({2, true, 10100, 20});
    EXPECT_EQ(book.best_ask(), 10100);                  // ask still there

    auto trades = book.submit({3, true, 10100, 100});
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], (Trade{3, 1, 10100, 30}));     // proves exactly 30 was left
    EXPECT_EQ(book.best_bid(), 10100);                  // 70 left over, now resting
}

TEST(MatchingTest, FifoAtSamePrice) {
    OrderBook book;
    book.add({1, false, 10100, 10});
    book.add({2, false, 10100, 10});
    auto trades = book.submit({3, true, 10100, 10});
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].sell_id, 1u);                   // oldest first
    EXPECT_TRUE(book.cancel(2));                        // the younger one is untouched
}

TEST(MatchingTest, SweepsMultipleLevels) {
    OrderBook book;
    book.add({1, false, 10100, 10});
    book.add({2, false, 10200, 10});
    book.add({3, false, 10300, 10});
    auto trades = book.submit({4, true, 10200, 25});
    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0], (Trade{4, 1, 10100, 10}));
    EXPECT_EQ(trades[1], (Trade{4, 2, 10200, 10}));
    EXPECT_EQ(book.best_ask(), 10300);                  // stopped at its limit price
    EXPECT_EQ(book.best_bid(), 10200);                  // 5 left over, rests at its limit
}

TEST(MatchingTest, TradesAtRestingPrice) {
    OrderBook book;
    book.add({1, false, 10100, 10});
    auto trades = book.submit({2, true, 10500, 10});    // willing to pay more
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].price, 10100);                  // but gets the resting price
}

TEST(MatchingTest, IncomingSellMatchesBids) {
    OrderBook book;
    book.add({1, true, 10000, 20});
    auto trades = book.submit({2, false, 10000, 20});
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], (Trade{1, 2, 10000, 20}));     // buy_id is the resting bid
    EXPECT_FALSE(book.best_bid().has_value());
}

TEST(MatchingTest, CancelAfterPartialFill) {
    OrderBook book;
    book.add({1, false, 10100, 50});
    book.submit({2, true, 10100, 20});
    EXPECT_TRUE(book.cancel(1));                        // partly filled order is still cancellable
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(MatchingTest, FilledOrderCannotBeCancelled) {
    OrderBook book;
    book.add({1, false, 10100, 30});
    book.submit({2, true, 10100, 30});
    EXPECT_FALSE(book.cancel(1));                       // proves orders_ was cleaned up
}

TEST(MatchingTest, SubmitDuplicateIdRejected) {
    OrderBook book;
    book.add({1, true, 10000, 10});
    book.add({2, false, 10100, 10});
    auto trades = book.submit({1, true, 10100, 10});    // ID 1 already resting
    EXPECT_TRUE(trades.empty());                        // must not trade at all
    EXPECT_EQ(book.best_ask(), 10100);
}
