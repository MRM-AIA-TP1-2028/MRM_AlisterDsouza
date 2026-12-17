// Owns the shared state (stock, prices, income) and is the only node that changes it.
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "cashier_system/msg/bill.hpp"
#include "cashier_system/msg/bill_result.hpp"
#include "cashier_system/msg/system_status.hpp"
#include "cashier_system/srv/get_status.hpp"

using cashier_system::msg::Bill;
using cashier_system::msg::BillResult;
using cashier_system::msg::SystemStatus;
using cashier_system::srv::GetStatus;

class InventoryNode : public rclcpp::Node
{
public:
  InventoryNode() : Node("inventory_node")
  {
    auto names = declare_parameter("item_names", std::vector<std::string>{});
    auto prices = declare_parameter("item_prices", std::vector<double>{});
    auto stock = declare_parameter("item_stock", std::vector<int64_t>{});
    declare_parameter("low_stock_threshold", 5);

    if (names.empty() || names.size() != prices.size() || names.size() != stock.size()) {
      throw std::runtime_error(
              "item_names, item_prices and item_stock must be non-empty and equal in length");
    }
    for (size_t i = 0; i < names.size(); ++i) {
      if (prices[i] < 0 || stock[i] < 0) {
        throw std::runtime_error("prices and stock cannot be negative");
      }
      items_[names[i]] = {prices[i], stock[i]};
    }

    // transient_local: nodes that start late still receive the latest status
    status_pub_ = create_publisher<SystemStatus>(
      "inventory_status", rclcpp::QoS(1).reliable().transient_local());
    result_pub_ = create_publisher<BillResult>("bill_result", 10);
    bill_sub_ = create_subscription<Bill>(
      "bills", 10, [this](const Bill & bill) {process(bill);});
    service_ = create_service<GetStatus>(
      "get_status",
      [this](const std::shared_ptr<GetStatus::Request>,
      std::shared_ptr<GetStatus::Response> response) {
        response->status = status();
      });

    status_pub_->publish(status());
    RCLCPP_INFO(get_logger(), "Inventory ready with %zu items", items_.size());
  }

private:
  struct Item
  {
    double price;
    int64_t stock;
  };

  void process(const Bill & bill)
  {
    BillResult result;
    result.bill_id = bill.bill_id;
    result.accepted = false;

    // 1. Validate the whole bill first, so a bad bill changes nothing
    std::map<std::string, int64_t> wanted;
    for (const auto & line : bill.items) {
      wanted[line.name] += line.quantity;
    }
    if (wanted.empty()) {
      result.message = "Bill is empty";
    }
    for (const auto & [name, qty] : wanted) {
      auto it = items_.find(name);
      if (it == items_.end()) {
        result.message = "Unknown item: " + name;
      } else if (qty <= 0) {
        result.message = "Quantity must be positive: " + name;
      } else if (qty > it->second.stock) {
        result.message = "Not enough stock: " + name;
      }
    }

    // 2. Apply it only if every line passed
    if (result.message.empty()) {
      const auto threshold = get_parameter("low_stock_threshold").as_int();
      for (const auto & [name, qty] : wanted) {
        Item & item = items_.at(name);
        item.stock -= qty;
        result.total += item.price * qty;
        if (item.stock <= threshold) {
          RCLCPP_WARN(get_logger(), "Low stock: %s (%ld left)", name.c_str(), item.stock);
        }
      }
      income_ += result.total;
      ++bills_processed_;
      result.accepted = true;
      result.message = "OK";
    }
    last_bill_id_ = bill.bill_id;

    RCLCPP_INFO(
      get_logger(), "Bill %u %s: %s | total %.2f | income %.2f", bill.bill_id,
      result.accepted ? "accepted" : "rejected", result.message.c_str(), result.total, income_);
    status_pub_->publish(status());
    result_pub_->publish(result);
  }

  SystemStatus status() const
  {
    SystemStatus s;
    for (const auto & [name, item] : items_) {
      s.names.push_back(name);
      s.prices.push_back(item.price);
      s.stock.push_back(item.stock);
    }
    s.income = income_;
    s.bills_processed = bills_processed_;
    s.last_bill_id = last_bill_id_;
    return s;
  }

  std::map<std::string, Item> items_;
  double income_ = 0.0;
  uint32_t bills_processed_ = 0;
  uint32_t last_bill_id_ = 0;
  rclcpp::Publisher<SystemStatus>::SharedPtr status_pub_;
  rclcpp::Publisher<BillResult>::SharedPtr result_pub_;
  rclcpp::Subscription<Bill>::SharedPtr bill_sub_;
  rclcpp::Service<GetStatus>::SharedPtr service_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<InventoryNode>());
  rclcpp::shutdown();
  return 0;
}
