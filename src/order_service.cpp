#include "order_service.h"

#include <stdexcept>

namespace tutorial {

OrderService::OrderService(PaymentGateway& payment, Notifier& notifier)
    : payment_(payment), notifier_(notifier) {}

bool OrderService::PlaceOrder(const Order& order) {
  if (order.amount <= 0) {
    throw std::invalid_argument("Order amount must be positive");
  }

  const bool charged = payment_.Charge(order.user_id, order.amount);
  if (charged) {
    notifier_.Send(order.user_id, "Order " + order.order_id + " confirmed");
    return true;
  }

  notifier_.Send(order.user_id, "Order " + order.order_id + " failed");
  return false;
}

int OrderService::PlaceBulkOrders(const std::vector<Order>& orders) {
  int succeeded = 0;
  for (const auto& order : orders) {
    if (PlaceOrder(order)) {
      ++succeeded;
    }
  }
  return succeeded;
}

}  // namespace tutorial
