#pragma once
#include "ome/types.hpp"
#include <type_traits>

namespace ome {
    class Trade 
    {

        OrderId maker_order_id_;
        OrderId taker_order_id_;
        InstrumentId instrument_id_;
        AccountId maker_account_id_;
        AccountId taker_account_id_;
        Side side_;
        Price price_;
        Quantity quantity_;
        Timestamp timestamp_;
        uint32_t padding_; // Padding for cache line alignment.
    public:
        Trade(OrderId maker_order_id, OrderId taker_order_id, InstrumentId instrument_id, AccountId maker_account_id, AccountId taker_account_id, Side side, Price price, Quantity quantity, Timestamp timestamp)
            : maker_order_id_(maker_order_id), taker_order_id_(taker_order_id), instrument_id_(instrument_id), maker_account_id_(maker_account_id), taker_account_id_(taker_account_id), side_(side), price_(price), quantity_(quantity), timestamp_(timestamp), padding_(0) {};
        Trade() = default;
        constexpr Trade(const Trade&) = default;
        constexpr Trade(Trade&&) = default;
        Trade& operator=(const Trade&) = default;
        Trade& operator=(Trade&&) = default;
        ~Trade() = default;
        
        [[nodiscard]] constexpr OrderId get_maker_order_id() const noexcept { return maker_order_id_; }
        [[nodiscard]] constexpr OrderId get_taker_order_id() const noexcept { return taker_order_id_; }
        [[nodiscard]] constexpr InstrumentId get_instrument_id() const noexcept { return instrument_id_; }
        [[nodiscard]] constexpr AccountId get_maker_account_id() const noexcept { return maker_account_id_; }
        [[nodiscard]] constexpr AccountId get_taker_account_id() const noexcept { return taker_account_id_; }
        [[nodiscard]] constexpr Side get_side() const noexcept { return side_; }
        [[nodiscard]] constexpr Price get_price() const noexcept { return price_; }
        [[nodiscard]] constexpr Quantity get_quantity() const noexcept { return quantity_; }
        [[nodiscard]] constexpr Timestamp get_timestamp() const noexcept { return timestamp_; }

         static_assert(std::is_trivially_copyable_v<Trade>, "Trade must be trivially copyable");
         static_assert(std::is_standard_layout_v<Trade>, "Trade must have standard layout");
         static_assert(sizeof(Trade) <= 64, "Trade struct should fit within a single cache line");
    };

}