#pragma once
#include "ome/logger.hpp"
#include "ome/order_book.hpp"
#include "ome/types.hpp"
#include "ome/types/Order.hpp"
#include "ome/types/Trade.hpp"
#include <vector>

namespace ome::matchingengine {
class Matchingengine {
public:
  explicit Matchingengine(InstrumentId instrument_id);

  // Entry Point
  std::vector<Trade> process_order(Order &incoming_order);

  // Accessor for order book (for testing/inspection)
  [[nodiscard]] const OrderBook &get_order_book() const noexcept {
    return book_;
  }
  [[nodiscard]] OrderBook &get_order_book() noexcept { return book_; }

private:
  OrderBook book_;

  // Cross Matching Logic
  void match_buy_order(Order &buy_order, std::vector<Trade> &trades);
  void match_sell_order(Order &sell_order, std::vector<Trade> &trades);
};
} // namespace ome::matchingengine