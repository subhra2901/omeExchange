#include "ome/logger.hpp"
#include "ome/order_book.hpp"
#include "ome/types/Order.hpp"
#include <gtest/gtest.h>

using namespace ome;

class OrderBookTest : public ::testing::Test {
protected:
  void SetUp() override {
    order_book = std::make_unique<OrderBook>(1); // Instrument ID 1
  }
  std::unique_ptr<OrderBook> order_book;
};
TEST_F(OrderBookTest, AddOrderandGetBestBidAsk) {
  OME_INFO << "Starting unit test for AddOrderandGetBestBidAsk";
  Order order{1,   1,  1, Side::Buy, OrderType::Limit, TimeInForce::GTC,
              100, 10, 0};
  Order order2{2,   2, 1, Side::Sell, OrderType::Limit, TimeInForce::GTC,
               110, 5, 0};

  EXPECT_TRUE(order_book->add_order(order));
  EXPECT_TRUE(order_book->add_order(order2));

  EXPECT_TRUE(order_book->order_exists(1));
  EXPECT_TRUE(order_book->order_exists(2));

  EXPECT_EQ(order_book->get_best_bid(), 100);
  EXPECT_EQ(order_book->get_best_ask(), 110);
}

TEST_F(OrderBookTest, CancelOrder) {
  OME_INFO << "Starting unit test for CancelOrder";
  Order order{1,   1,  1, Side::Buy, OrderType::Limit, TimeInForce::GTC,
              100, 10, 0};
  EXPECT_TRUE(order_book->add_order(order));
  EXPECT_TRUE(order_book->order_exists(1));

  EXPECT_TRUE(order_book->cancel_order(1));
  EXPECT_FALSE(order_book->order_exists(1));
  EXPECT_EQ(order_book->get_best_bid(), std::nullopt); // No bids left
}

TEST_F(OrderBookTest, ModifyOrder) {
  OME_INFO << "Starting unit test for ModifyOrder";
  Order order{1,   1,  1, Side::Buy, OrderType::Limit, TimeInForce::GTC,
              100, 10, 0};
  EXPECT_TRUE(order_book->add_order(order));
  EXPECT_TRUE(order_book->order_exists(1));

  EXPECT_TRUE(
      order_book->modify_order(1, 90, 5)); // Modify to lower price and quantity
  EXPECT_EQ(order_book->get_best_bid(), 90); // Best bid should now be 90
}