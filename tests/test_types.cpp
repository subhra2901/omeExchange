#include <gtest/gtest.h>
#include "ome/types/Order.hpp"

using namespace ome;

TEST(OrderTypesTest, ActiveStatusCheck)
{
    Order order{1, 1, 1001, Side::Buy, OrderType::Limit, TimeInForce::GTC, 10000, 10, 1627847283000000000};
    

    EXPECT_EQ(order.get_status(), OrderStatus::New);
    EXPECT_TRUE(order.is_active());
    // Simulate a fill
    order.set_leaves_quantity(0);
    order.set_status(OrderStatus::Filled);
    EXPECT_FALSE(order.is_active());
}

TEST(OrderTypes, MemoryLayout)
{
    EXPECT_LE(sizeof(Order), 64) << "Order struct size exceeds cache line size.";
}