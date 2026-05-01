#include "ome/matchingengine.hpp"
#include "ome/logger.hpp"
#include "ome/order_book.hpp"
#include "ome/types.hpp"
#include "ome/types/Trade.hpp"
#include <algorithm>

namespace ome::matchingengine {

Matchingengine::Matchingengine(InstrumentId instrument_id)
    : book_(instrument_id) {}

std::vector<Trade> Matchingengine::process_order(Order &incoming_order) {
  std::vector<Trade> trades;

  OME_INFO << "Processing order: " << incoming_order.get_id() << " | "
           << (incoming_order.get_side() == Side::Buy ? "Buy" : "Sell")
           << " | Price: " << std::to_string(incoming_order.get_price())
           << " | Qty: " << std::to_string(incoming_order.get_quantity());

  // Match based on order type
  if (incoming_order.get_side() == Side::Buy) {
    match_buy_order((incoming_order), trades);
  } else {
    match_sell_order((incoming_order), trades);
  }
  // If there's remaining quantity, add to book
  if (!Order::is_filled(incoming_order)) {
    book_.add_order(incoming_order);
  }
  return trades;
}

void Matchingengine::match_buy_order(Order &buy_order,
                                     std::vector<Trade> &trades) {
  while (Order::is_filled(buy_order) == false) {
    PriceLevel *best_ask = book_.get_best_ask_level();

    if (best_ask == nullptr || best_ask->price > buy_order.get_price()) {
      break;
    }

    while (Order::is_filled(buy_order) == false && !best_ask->orders.empty()) {
      Order &sell_order = best_ask->orders.front();
      Quantity trade_qty =
          std::min(buy_order.get_leaves_quantity(), sell_order.get_leaves_quantity());
      Price trade_price = sell_order.get_price();

      // Create Trade
      trades.emplace_back(
          sell_order.get_id(), buy_order.get_id(),
          buy_order.get_instrument_id(), sell_order.get_account_id(),
          buy_order.get_account_id(), trade_price, trade_qty,
          std::chrono::duration_cast<std::chrono::milliseconds>(
              std::chrono::system_clock::now().time_since_epoch())
              .count());
      OME_INFO << "Trade executed: BuyOrder " << buy_order.get_id()
               << " matched with SellOrder " << sell_order.get_id()
               << " for Qty: " << trade_qty << " at Price: " << trade_price;
      // Update Orders
      buy_order.fill(trade_qty);
      sell_order.fill(trade_qty);

      if (Order::is_filled(sell_order)) {
        book_.remove_top_order_from_level(Side::Sell, sell_order.get_price());
      } else {
        book_.modify_order(sell_order.get_id(), sell_order.get_price(),
                           sell_order.get_quantity() - trade_qty);
      }
    }
  }
}

void Matchingengine::match_sell_order(Order &sell_order,
                                      std::vector<Trade> &trades) {
  while (Order::is_filled(sell_order) == false) {
    PriceLevel *best_bid = book_.get_best_bid_level();

    if (best_bid == nullptr || best_bid->price < sell_order.get_price()) {
      break;
    }

    while (Order::is_filled(sell_order) == false && !best_bid->orders.empty()) {
      Order &buy_order = best_bid->orders.front();
      Quantity trade_qty =
          std::min(sell_order.get_leaves_quantity(), buy_order.get_leaves_quantity());
      Price trade_price = buy_order.get_price();

      // Create Trade
      trades.emplace_back(
          sell_order.get_id(), buy_order.get_id(),
          buy_order.get_instrument_id(), sell_order.get_account_id(),
          buy_order.get_account_id(), trade_price, trade_qty,
          std::chrono::duration_cast<std::chrono::milliseconds>(
              std::chrono::system_clock::now().time_since_epoch())
              .count());
      OME_INFO << "Trade executed: SellOrder " << sell_order.get_id()
               << " matched with BuyOrder " << buy_order.get_id()
               << " for Qty: " << trade_qty << " at Price: " << trade_price;
      // Update Orders
      sell_order.fill(trade_qty);
      buy_order.fill(trade_qty);

      if (Order::is_filled(buy_order)) {
        book_.remove_top_order_from_level(Side::Buy, buy_order.get_price());
      } else {
        book_.modify_order(buy_order.get_id(), buy_order.get_price(),
                           buy_order.get_quantity() - trade_qty);
      }
    }
  }
}
} // namespace ome::matchingengine