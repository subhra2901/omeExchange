#pragma once

#include "ome/types.hpp"
#include <map>
#include "ome/types/Order.hpp"
#include <list>
#include <unordered_map>
#include <optional>

namespace ome
{
    // // A single price level containing a FIFO queue of orders
    struct PriceLevel
    {
        Price price;
        Quantity total_quantity{0}; // Total quantity available at this price level
        std::list<Order> orders; // FIFO queue of orders at this price level
    };

    class OrderBook
    {
    public:
        explicit OrderBook(InstrumentId instrument_id) ;

        //Core crud operations
        bool add_order(Order order);
        bool modify_order(OrderId order_id,Price new_price, Quantity new_quantity);
        bool cancel_order(OrderId order_id);

        //Qyuery operations
        [[nodiscard]] InstrumentId get_instrument_id() const noexcept { return instrument_; }
        [[nodiscard]] std::optional<Price> get_best_bid() const noexcept;
        [[nodiscard]] std::optional<Price> get_best_ask() const noexcept;
        

        PriceLevel* get_best_bid_level() const;
        PriceLevel* get_best_ask_level() const;

        //Validation
        [[nodiscard]] bool order_exists(OrderId order_id) const noexcept;
        void remove_top_order_from_level(Side side, Price price);
        
    private:
        InstrumentId instrument_;

        // Using a map to maintain sorted price levels for bids and asks
        std::map<Price, PriceLevel, std::greater<>> bids_; // Sorted in descending order for best bid retrieval
        std::map<Price, PriceLevel> asks_;

        /// O(1) lookup for cancels/modifies: OrderId -> iterator to the exact order in the std::list
        // and a pointer to the map level so we know where it lives.
        struct OrderTracker
        {
            Side side;
            Price price;
            std::list<Order>::iterator list_it; // Iterator to the order in the price level
        };
        std::unordered_map<OrderId, OrderTracker> order_map_;
        
    };
} //ome