#include "ome/matchingengine.hpp"
#include "ome/types.hpp"
#include <ome/utils.hpp>
#include <ome/logger.hpp>
#include <gtest/gtest.h>

using namespace  ome;
class MatchingEngineTest : public ::testing::Test {
protected:
  matchingengine::Matchingengine engine{100};

  Order create_order(OrderId id, AccountId account_id, Side side, Price price, Quantity qty) {
    Order order;
    try{
        OME_DEBUG << "Creating order with ID: " << id << ", Account ID: " << account_id
                  << ", Side: " << (side == Side::Buy ? "Buy" : "Sell")
                  << ", Price: " << price << ", Quantity: " << qty;
         order = Order(id, account_id, 100, side, OrderType::Limit, TimeInForce::GTC, price, qty, get_current_timestamp_ns());
    } 
    catch (const std::exception& e) {
        OME_ERROR << "Error creating order: " << e.what();
    }
    return order;
  }
};

TEST_F(MatchingEngineTest, ExactMatchGeneratesOneTrade)
{   
    OME_INFO << "Starting test: ExactMatchGeneratesOneTrade";
    Order order = create_order(1, 101,Side::Sell,10000,50);
    engine.process_order(order);

    //Generate Trades
    Order buy_order = create_order(2, 102,Side::Buy,10000,50);
    auto trades = engine.process_order(buy_order);

    //Expect one trade with full quantity filled at the correct price
    ASSERT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].get_price(), 10000);
    EXPECT_EQ(trades[0].get_quantity(), 50);
    EXPECT_EQ(trades[0].get_maker_account_id(), 101);
    EXPECT_EQ(trades[0].get_taker_account_id(), 102);
    EXPECT_EQ(trades[0].get_maker_order_id(), 1);
    EXPECT_EQ(trades[0].get_taker_order_id(), 2);

    //Book should be empty after the trade
    EXPECT_FALSE(engine.get_order_book().get_best_bid().has_value());
    EXPECT_FALSE(engine.get_order_book().get_best_ask().has_value());
}

TEST_F(MatchingEngineTest, PartialFillGeneratesMultipleTrades)
{
    OME_INFO << "Starting test: PartialFillGeneratesMultipleTrades";
    Order order1 = create_order(1, 101,Side::Sell,10000,50);
    Order order2 = create_order(2, 102,Side::Sell,10000,30);
    engine.process_order(order1);
    engine.process_order(order2);

    //Generate Trades
    Order buy_order = create_order(3, 103,Side::Buy,10000,70);
    auto trades = engine.process_order(buy_order);

    //Expect two trades: first for 50 and second for 20
    ASSERT_EQ(trades.size(), 2);
    EXPECT_EQ(trades[0].get_price(), 10000);
    EXPECT_EQ(trades[0].get_quantity(), 50);
    EXPECT_EQ(trades[0].get_maker_account_id(), 101);
    EXPECT_EQ(trades[0].get_taker_account_id(), 103);
    EXPECT_EQ(trades[0].get_maker_order_id(), 1);
    EXPECT_EQ(trades[0].get_taker_order_id(), 3);

    EXPECT_EQ(trades[1].get_price(), 10000);
    EXPECT_EQ(trades[1].get_quantity(), 20);
    EXPECT_EQ(trades[1].get_maker_account_id(), 102);
    EXPECT_EQ(trades[1].get_taker_account_id(), 103);
    EXPECT_EQ(trades[1].get_maker_order_id(), 2);
    EXPECT_EQ(trades[1].get_taker_order_id(), 3);

    //Book should have one remaining sell order with quantity 10
    auto best_ask = engine.get_order_book().get_best_ask();
    ASSERT_TRUE(best_ask.has_value());
    EXPECT_EQ(best_ask.value(), 10000);
    EXPECT_EQ(engine.get_order_book().get_best_ask_level()->orders.front().get_leaves_quantity(), 10);

    auto best_ask_level = engine.get_order_book().get_best_ask_level();
    ASSERT_NE(best_ask_level, nullptr);
    EXPECT_EQ(best_ask_level->price, 10000);
    
}

TEST_F(MatchingEngineTest, PricePriorityMakerDictatesPrice)
{
    //sellet wants to sell at 10000, buyer wants to buy at 10500. Trade should happen at 10000 (maker price)
    OME_INFO << "Starting test: PricePriorityMakerDictatesPrice";
    Order sell_order = create_order(1, 101,Side::Sell,10000,50);
    engine.process_order(sell_order);
    Order buy_order = create_order(2, 102,Side::Buy,10500,50);
    auto trades = engine.process_order(buy_order);
    ASSERT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].get_price(), 10000); //Trade should happen at maker price (10000) not taker price (10500)
    EXPECT_EQ(trades[0].get_quantity(), 50);
    EXPECT_EQ(trades[0].get_maker_account_id(), 101);
    EXPECT_EQ(trades[0].get_taker_account_id(), 102);
    EXPECT_EQ(trades[0].get_maker_order_id(), 1);
    EXPECT_EQ(trades[0].get_taker_order_id(), 2);   
}


