#include <gtest/gtest.h>
#include "ome/types.hpp"

using namespace ome;

TEST(OrderTypesTest, ActiveStatusCheck)
{
    Order order;
    order.id = 1;
    order.instrument_id = 1001;
    order.side = Side::Buy;
    order.type = OrderType::Limit;
    order.tif = TimeInForce::GTC;
    order.price = 10000; // $100.00
    order.quantity = 10;
    order.leaves_quantity = 10;
    order.timestamp = 1627847283000000000; // Example timestamp
    order.status = OrderStatus::New;

    EXPECT_EQ(order.status, OrderStatus::New);
    EXPECT_TRUE(order.is_active());
    // Simulate a fill
    order.leaves_quantity = 0;
    order.status = OrderStatus::Filled;
    EXPECT_FALSE(order.is_active());
}

TEST(OrderTypes, MemoryLayout)
{
    EXPECT_LE(sizeof(Order), 64) << "Order struct size exceeds cache line size.";
}