#pragma once
#include "ome/types.hpp"

#include <algorithm>
#include <cstdint>
#include <type_traits>


namespace ome {
class Order 
{
        OrderId id_;
        AccountId account_id_;
        InstrumentId instrument_id_;
        Side side_;
        OrderType type_;
        TimeInForce tif_;
        Price price_;
        Quantity quantity_;
        Quantity leaves_quantity_; // Quantity remaining to be filled.
        uint64_t timestamp_;
        OrderStatus status_;

    public:
        Order(OrderId id, AccountId account_id, InstrumentId instrument_id, Side side, OrderType type, TimeInForce tif, Price price, Quantity quantity, Timestamp timestamp)
            : id_(id), account_id_(account_id), instrument_id_(instrument_id), side_(side), type_(type), tif_(tif), price_(price), quantity_(quantity), leaves_quantity_(quantity), timestamp_(timestamp), status_(OrderStatus::New) {};
        Order() = default;

        //Rule of zero: no need for custom destructor, copy/move constructors, or copy/move assignment operators.
        constexpr Order(const Order&) = default;
        constexpr Order(Order&&) = default;
        Order& operator=(const Order&) = default;
        Order& operator=(Order&&) = default;
        ~Order() = default;

        // Getters and setters for all member variables.
        [[nodiscard]] constexpr OrderId get_id() const noexcept { return id_; } 
        [[nodiscard]] constexpr AccountId get_account_id() const noexcept { return account_id_; }   
        [[nodiscard]] constexpr InstrumentId get_instrument_id() const noexcept { return instrument_id_; }
        [[nodiscard]] constexpr Side get_side() const noexcept { return side_; }
        [[nodiscard]] constexpr OrderType get_type() const noexcept { return type_; }
        [[nodiscard]] constexpr TimeInForce get_tif() const noexcept { return tif_; }
        [[nodiscard]] constexpr Price get_price() const noexcept { return price_; }
        [[nodiscard]] constexpr Quantity get_quantity() const noexcept { return quantity_; }
        [[nodiscard]] constexpr Quantity get_leaves_quantity() const noexcept { return leaves_quantity_; }
        [[nodiscard]] constexpr Timestamp get_timestamp() const noexcept { return timestamp_; }
        [[nodiscard]] constexpr OrderStatus get_status() const noexcept { return status_; }

        constexpr void set_status(OrderStatus status) noexcept { status_ = status; }
        constexpr void set_leaves_quantity(Quantity leaves_quantity) noexcept { leaves_quantity_ = leaves_quantity; }
        constexpr void set_quantity(Quantity quantity) noexcept { quantity_ = quantity; }
        constexpr void set_price(Price price) noexcept { price_ = price; }

        constexpr void fill(Quantity fill_quantity) noexcept {
            fill_quantity = std::min(fill_quantity, leaves_quantity_); // Prevent overfilling.
            
            leaves_quantity_ -= fill_quantity;
            if (leaves_quantity_ == 0) {
                status_ = OrderStatus::Filled;
            } else {
                status_ = OrderStatus::PartiallyFilled;
            }
        }  
        
        constexpr void cancel() noexcept {
            if (status_ == OrderStatus::New || status_ == OrderStatus::PartiallyFilled) {
                status_ = OrderStatus::Cancelled;
            }
            leaves_quantity_ = 0; // Cancelled orders have no remaining quantity.
        }
        static constexpr bool is_valid(const Order& order) noexcept {
            return order.get_quantity() > 0 && order.get_price() > 0 && (order.get_side() == Side::Buy || order.get_side() == Side::Sell);
        }
        static constexpr bool is_filled(const Order& order) noexcept {
            return order.get_status() == OrderStatus::Filled;
        }
        static constexpr bool is_cancelled(const Order& order) noexcept {
            return order.get_status() == OrderStatus::Cancelled;
        }
        [[nodiscard]] constexpr bool is_active() const noexcept {
            return status_ == OrderStatus::New || status_ == OrderStatus::PartiallyFilled;
        }
}; 
    
    static_assert(std::is_trivially_copyable_v<Order>, "Order must be trivially copyable");
    static_assert(std::is_standard_layout_v<Order>, "Order must have standard layout");
    static_assert(sizeof(Order) <= 64, "Order struct should fit within a single cache line");
} // namespace ome