#include <gtest/gtest.h>
#include "orderbook.hpp"

TEST(OrderBookTest, BestBigAfterAddingBuy){
    OrderBook book;
    book.add({1, true, 10000, 50});
    EXPECT_EQ(book.best_bid(), 10000);
}

TEST(OrderBookTest, HigherBidWins) {
    OrderBook book;
    book.add({1, true,  10000, 50});
    book.add({2, true, 10050, 20});
    EXPECT_EQ(book.best_bid(), 10050);
}

TEST(OrderBookTest, BestAskAfterAddingSell) {
    OrderBook book;
    book.add({1, false, 10100, 30});   // false = sell
    EXPECT_EQ(book.best_ask(), 10100);
}

TEST(OrderBookTest, LowerAskWins) {
    OrderBook book;
    book.add({1, false, 10100, 30});
    book.add({2, false, 10050, 10});
    EXPECT_EQ(book.best_ask(), 10050);
}

TEST(OrderBookTest, EmptyBookReturnsZero) {
    OrderBook book;
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value()); 
}

TEST(OrderBookTest, BidsAndAsksStaySeparate) {
    OrderBook book;
    book.add({1, true, 10000, 50});
    book.add({2, false, 10100, 30});
    EXPECT_EQ(book.best_bid(), 10000);
    EXPECT_EQ(book.best_ask(), 10100);
}

TEST(OrderBookTest, CancelOnlyOderEmptiesBook) {
    OrderBook book;
    book.add({1, true, 10000, 50});
    EXPECT_TRUE(book.cancel(1));
    EXPECT_FALSE(book.best_bid().has_value()); 
}

TEST(OrderBookTest, CancelOneOfSeveralAtSamePriceKeepsOthers) {
    OrderBook book;
    book.add({1, true, 10000, 50});
    book.add({2, true, 10000, 20});
    book.add({3, true, 10000, 10});

    EXPECT_TRUE(book.cancel(2));            // remove the middle one
    EXPECT_EQ(book.best_bid(), 10000);      // price level still exists

    EXPECT_TRUE(book.cancel(1));            // the others are still findable
    EXPECT_TRUE(book.cancel(3));
    EXPECT_FALSE(book.best_bid().has_value());           // now the level is gone
}

TEST(OrderBookTest, CancelBestBidPromotesNext) {
    OrderBook book;
    book.add({1, true, 10000, 50});
    book.add({2, true, 10050, 20});
    EXPECT_EQ(book.best_bid(), 10050);

    EXPECT_TRUE(book.cancel(2));
    EXPECT_EQ(book.best_bid(), 10000);
}

TEST(OrderBookTest, CancelSellOrder) {
    OrderBook book;
    book.add({1, false, 10100, 30});
    book.add({2, false, 10050, 10});
    book.add({3, true,  10000, 50});        // a bid that must not be touched

    EXPECT_TRUE(book.cancel(2));
    EXPECT_EQ(book.best_ask(), 10100);      // next ask promoted
    EXPECT_EQ(book.best_bid(), 10000);      // bid side unaffected
}

TEST(OrderBookTest, CancelUnknownOrTwiceReturnsFalse) {
    OrderBook book;
    EXPECT_FALSE(book.cancel(99));          // empty book, unknown ID

    book.add({1, true, 10000, 50});
    EXPECT_FALSE(book.cancel(99));          // non-empty book, unknown ID
    EXPECT_TRUE(book.cancel(1));
    EXPECT_FALSE(book.cancel(1));           // already cancelled
    EXPECT_FALSE(book.best_bid().has_value());           // the failed cancels changed nothing
}

TEST(OrderBookTest, DuplicateIdRejected) {
    OrderBook book;
    EXPECT_TRUE(book.add({1, true, 10000, 50}));
    EXPECT_FALSE(book.add({1, true, 10050, 20}));   // same ID, different price
    EXPECT_EQ(book.best_bid(), 10000);              // second add had no effect
}