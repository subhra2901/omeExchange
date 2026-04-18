#include "ome/order_book.hpp"
#include "ome/logger.hpp"
#include "ome/types.hpp"

namespace ome
{
    OrderBook::OrderBook(InstrumentId instrument_id) : instrument_(instrument_id)
    {
        OME_INFO("Created OrderBook for Instrument: {}", instrument_id);
    }

    bool OrderBook::add_order(Order order)
    {
        if(order_exists(order.order_id))
        {
            OME_WARN("Attempted to add order with duplicate OrderId: {}", order.id);
            return false; // Order ID must be unique
        }

        // Initialize leaves_qty if this is a brand new order
        if (order.status == OrderStatus::PendingNew || order.status == OrderStatus::New) {
            order.leaves_quantity = order.quantity;
            order.status = OrderStatus::New;
        }
        if (order.side == Side::Buy)
        {
            auto& level = bids_[order.price];
            level.price = order.price; // Ensure price is set
            level.orders.push_back(order);
            level.total_quantity += order.leaves_quantity;
            order_map_[order.id] = {.side=order.side, .price=order.price, .list_it=std::prev(level.orders.end())};
        }
        else
        {
            auto& level = asks_[order.price];
            level.price = order.price; // Ensure price is set
            level.orders.push_back(order);
            level.total_quantity += order.leaves_quantity;
            order_map_[order.id] = {.side=order.side, .price=order.price, .list_it=std::prev(level.orders.end())};
        }

        OME_TRACE("Added Order {} to book. Side: {}, Price: {}, Qty: {}", 
                  order.id, static_cast<int>(order.side), order.price, order.leaves_quantity);
        return true;
    }

    bool OrderBook::order_exists(OrderId order_id) const noexcept
    {
        return order_map_.contains(order_id);
    }

    std::optional <Price> OrderBook::get_best_bid() const noexcept
    {
        if (bids_.empty()) {
            return std::nullopt;
        }
        return bids_.begin()->first; // Best bid is the first element in the map
    }

    std::optional <Price> OrderBook::get_best_ask() const noexcept
    {
        if (asks_.empty()) {
            return std::nullopt;
        }
        return asks_.begin()->first; // Best ask is the first element in the map
    }
    
}