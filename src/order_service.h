#pragma once

#include <string>
#include <vector>

namespace tutorial {

struct Order {
  std::string order_id;
  std::string user_id;
  int amount = 0;
};

// 決済サービスとの連携インターフェース (GoogleMock の差し替え対象)
class PaymentGateway {
 public:
  virtual ~PaymentGateway() = default;
  virtual bool Charge(const std::string& user_id, int amount) = 0;
};

// 通知サービスとの連携インターフェース (GoogleMock の差し替え対象)
class Notifier {
 public:
  virtual ~Notifier() = default;
  virtual void Send(const std::string& user_id, const std::string& message) = 0;
};

class OrderService {
 public:
  OrderService(PaymentGateway& payment, Notifier& notifier);

  // 注文を決済し、成否に応じた通知を送る。決済成功なら true を返す。
  bool PlaceOrder(const Order& order);

  // 複数注文を順に処理し、成功件数を返す。
  int PlaceBulkOrders(const std::vector<Order>& orders);

 private:
  PaymentGateway& payment_;
  Notifier& notifier_;
};

}  // namespace tutorial
