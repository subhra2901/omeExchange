#include "ome/order_book.hpp"
#include "ome/logger.hpp"
#include "ome/types.hpp"
#include "ome/types/Order.hpp"

namespace ome
{
    OrderBook::OrderBook(InstrumentId instrument_id) : instrument_(instrument_id)
    {
        OME_INFO("Created OrderBook for Instrument: {}", instrument_id);
    }

    bool OrderBook::add_order(Order order)
    {
        if(order_exists(order.get_id()))
        {
            OME_WARN("Attempted to add order with duplicate OrderId: {}", order.get_id());
            return false; // Order ID must be unique
        }

        // Initialize leaves_qty if this is a brand new order
        if (order.get_status() == OrderStatus::PendingNew || order.get_status() == OrderStatus::New) {
            order.set_leaves_quantity(order.get_quantity());
            order.set_status(OrderStatus::New);
        }
        if (order.get_side() == Side::Buy)
        {
            auto& level = bids_[order.get_price()];
            level.price = order.get_price(); // Ensure price is set
            level.orders.push_back(order);
            level.total_quantity += order.get_leaves_quantity();
            order_map_[order.get_id()] = {.side=order.get_side(), .price=order.get_price(), .list_it=std::prev(level.orders.end())};
        }
        else
        {
            auto& level = asks_[order.get_price()];
            level.price = order.get_price(); // Ensure price is set
            level.orders.push_back(order);
            level.total_quantity += order.get_leaves_quantity();
            order_map_[order.get_id()] = {.side=order.get_side(), .price=order.get_price(), .list_it=std::prev(level.orders.end())};
        }

        OME_TRACE("Added Order {} to book. Side: {}, Price: {}, Qty: {}", 
                  order.get_id(), static_cast<int>(order.get_side()), order.get_price(), order.get_leaves_quantity());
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
    bool OrderBook::cancel_order(OrderId order_id)
    {   
        auto it = order_map_.find(order_id);
        if (it == order_map_.end()) {
            OME_WARN("Attempted to cancel non-existent OrderId: {}", order_id);
            return false; // Order not found
        }
        OrderTracker& tracker = it->second;

        if(tracker.side == Side::Buy)
        {
            auto& level = bids_[tracker.price];
            level.total_quantity -= tracker.list_it->get_leaves_quantity();
            level.orders.erase(tracker.list_it);
            if (level.orders.empty()) {
                bids_.erase(tracker.price); // Remove price level if no orders left
            }
            if(level.orders.empty())
            {
                OME_TRACE("Removed price level {} from bids after cancellation", tracker.price);
                bids_.erase(tracker.price);
            }
        }
        else
        {
            auto& level = asks_[tracker.price];
            level.total_quantity -= tracker.list_it->get_leaves_quantity();
            level.orders.erase(tracker.list_it);
            if (level.orders.empty()) {
                asks_.erase(tracker.price); // Remove price level if no orders left
            }
            if(level.orders.empty())
            {
                OME_TRACE("Removed price level {} from asks after cancellation", tracker.price);
                asks_.erase(tracker.price);
            }
        }
        order_map_.erase(it); // Remove from order map
        OME_TRACE("Cancelled Order {} from book. Side: {}, Price: {}", 
                  order_id, static_cast<int>(tracker.side), tracker.price);
        return true;
    }
    bool OrderBook::modify_order(OrderId order_id,Price new_price, Quantity new_quantity)
    {
        auto it = order_map_.find(order_id);
        if (it == order_map_.end()) {
            OME_WARN("Attempted to modify non-existent OrderId: {}", order_id);
            return false; // Order not found
        }
        OrderTracker& tracker = it->second;
        Order order = *(tracker.list_it);

        bool losses_priority = (new_price != order.get_price()) || (new_quantity > order.get_leaves_quantity());
        if(!losses_priority)
        {
            // If price is changing or quantity is increasing, we can simply update in place
            order.set_leaves_quantity(new_quantity);
            order.set_price(new_price);
            *(tracker.list_it) = order; // Update the order in the list
            if(tracker.side == Side::Buy)
            {
                auto& level = bids_[tracker.price];
                level.total_quantity += (new_quantity - order.get_leaves_quantity());
            }
            else
            {
                auto& level = asks_[tracker.price];
                level.total_quantity += (new_quantity - order.get_leaves_quantity());
            }
            OME_TRACE("Modified Order {} in place. New Price: {}, New Qty: {}", 
                      order_id, new_price, new_quantity);
        }
        else
        {
            // If quantity is decreasing at the same price, we need to remove and re-add to maintain FIFO
            cancel_order(order_id); // Remove from current level
            order.set_leaves_quantity(new_quantity);
            order.set_price(new_price); // Price is same but we set it for clarity
            order.set_quantity(new_quantity); // Update total quantity as well
            add_order(order); // Re-add with updated quantity (price is same)
            OME_TRACE("Modified Order {} with loss of priority. Price: {}, New Qty: {}", 
                      order_id, new_price, new_quantity);
        }
        // Remove from current level
        return true;
    }
} // namespace ome