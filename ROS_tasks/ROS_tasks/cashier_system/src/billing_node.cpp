// Builds bills from keyboard input and publishes them.
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <atomic>
#include <cstdint>

#include "rclcpp/rclcpp.hpp"
#include "cashier_system/msg/bill.hpp"
#include "cashier_system/msg/bill_item.hpp"
#include "cashier_system/msg/bill_result.hpp"
#include "cashier_system/msg/system_status.hpp"

using cashier_system::msg::Bill;
using cashier_system::msg::BillItem;
using cashier_system::msg::BillResult;
using cashier_system::msg::SystemStatus;

class BillingNode : public rclcpp::Node
{
public:
  BillingNode() : Node("billing_node")
  {
    bill_pub_ = create_publisher<Bill>("bills", 10);
    result_sub_ = create_subscription<BillResult>(
      "bill_result", 10, [](const BillResult & r) {
        if (r.accepted) {
          std::cout << "\n[Bill " << r.bill_id << "] ACCEPTED, total Rs " << r.total << std::endl;
        } else {
          std::cout << "\n[Bill " << r.bill_id << "] REJECTED: " << r.message << std::endl;
        }
      });
    // Continue numbering from the inventory node if this node is restarted
    status_sub_ = create_subscription<SystemStatus>(
      "inventory_status", rclcpp::QoS(1).reliable().transient_local(),
      [this](const SystemStatus & s) {
        if (s.last_bill_id >= next_id_) {next_id_ = s.last_bill_id + 1;}
      });
  }

  bool publish(Bill bill)
  {
    if (bill_pub_->get_subscription_count() == 0) {
      std::cout << "Inventory node not found, bill kept. Try 'done' again." << std::endl;
      return false;
    }
    bill.bill_id = next_id_++;
    bill_pub_->publish(bill);
    return true;
  }

private:
  std::atomic<uint32_t> next_id_{1};
  rclcpp::Publisher<Bill>::SharedPtr bill_pub_;
  rclcpp::Subscription<BillResult>::SharedPtr result_sub_;
  rclcpp::Subscription<SystemStatus>::SharedPtr status_sub_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<BillingNode>();
  std::thread spinner([node]() {rclcpp::spin(node);});  // callbacks run here

  std::cout << "Enter '<item> <quantity>' per line, 'done' to send the bill,\n"
    "'clear' to discard it, 'quit' to exit." << std::endl;

  Bill bill;
  std::string line;
  while (rclcpp::ok() && std::cout << "> " && std::getline(std::cin, line)) {
    std::istringstream in(line);
    std::string word, extra;
    long quantity = 0;
    if (!(in >> word)) {continue;}

    if (word == "quit") {
      break;
    } else if (word == "clear") {
      bill.items.clear();
    } else if (word == "done") {
      if (bill.items.empty()) {
        std::cout << "Add at least one item first." << std::endl;
      } else if (node->publish(bill)) {
        bill.items.clear();
      }
    } else if (in >> quantity && quantity > 0 && quantity <= 1000000 && !(in >> extra)) {
      BillItem item;
      item.name = word;
      item.quantity = static_cast<uint32_t>(quantity);
      bill.items.push_back(item);
      std::cout << "Added " << quantity << " x " << word << std::endl;
    } else {
      std::cout << "Invalid input. Example: milk 2" << std::endl;
    }
  }

  rclcpp::shutdown();
  spinner.join();
  return 0;
}
