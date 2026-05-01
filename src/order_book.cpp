#include "ome/order_book.hpp"
#include "ome/logger.hpp"
#include "ome/types.hpp"
#include "ome/types/Order.hpp"

namespace ome
{
    OrderBook::OrderBook(InstrumentId instrument_id) : instrument_(instrument_id)
    {
        OME_INFO << "Created OrderBook for Instrument: " << instrument_id;
    }

    bool OrderBook::add_order(Order order)
    {
        if(order_exists(order.get_id()))
        {
            OME_ERROR << "Attempted to add order with duplicate OrderId: " << order.get_id();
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

        OME_TRACE << "Added Order " << order.get_id() << " to book. Side: " 
                  << static_cast<int>(order.get_side()) << ", Price: " << order.get_price() 
                  << ", Qty: " << order.get_leaves_quantity();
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
            OME_ERROR << "Attempted to cancel non-existent OrderId: " << order_id;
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
                OME_TRACE << "Removed price level " << tracker.price << " from bids after cancellation";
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
                OME_TRACE << "Removed price level " << tracker.price << " from asks after cancellation";
                asks_.erase(tracker.price);
            }
        }
        order_map_.erase(it); // Remove from order map
        OME_TRACE << "Cancelled Order " << order_id << " from book. Side: " 
                  << static_cast<int>(tracker.side) << ", Price: " << tracker.price;
        return true;
    }
    bool OrderBook::modify_order(OrderId order_id,Price new_price, Quantity new_quantity)
    {
        auto it = order_map_.find(order_id);
        if (it == order_map_.end()) {
            OME_WARN << "Attempted to modify non-existent OrderId: " << order_id;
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
            OME_TRACE << "Modified Order " << order_id << " in place. New Price: " 
                      << new_price << ", New Qty: " << new_quantity;
        }
        else
        {
            // If quantity is decreasing at the same price, we need to remove and re-add to maintain FIFO
            cancel_order(order_id); // Remove from current level
            order.set_leaves_quantity(new_quantity);
            order.set_price(new_price); // Price is same but we set it for clarity
            order.set_quantity(new_quantity); // Update total quantity as well
            add_order(order); // Re-add with updated quantity (price is same)
            OME_TRACE << "Modified Order " << order_id << " with loss of priority. Price: " 
                      << new_price << ", New Qty: " << new_quantity;
        }
        // Remove from current level
        return true;
    }
    PriceLevel* OrderBook::get_best_bid_level() const
    {
        if (bids_.empty()) {
            return nullptr; // No bids available
        }
        return const_cast<PriceLevel*>(&bids_.begin()->second); // Return pointer to best bid level
    }
    PriceLevel* OrderBook::get_best_ask_level() const
    {
        if (asks_.empty()) {
            return nullptr; // No asks available
        }
        return const_cast<PriceLevel*>(&asks_.begin()->second); // Return pointer to best ask level
    }
   
    void OrderBook::remove_top_order_from_level(Side side, Price price)
    {
        if (side == Side::Buy)
        {
            auto it = bids_.find(price);
            if (it != bids_.end() && !it->second.orders.empty())
            {
                OrderId top_order_id = it->second.orders.front().get_id();
                cancel_order(top_order_id); // This will handle removing from order map and price level
            }
        }
        else
        {
            auto it = asks_.find(price);
            if (it != asks_.end() && !it->second.orders.empty())
            {
                OrderId top_order_id = it->second.orders.front().get_id();
                cancel_order(top_order_id); // This will handle removing from order map and price level
            }
        }
    }
    

} // namespace ome