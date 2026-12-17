// Lets the user view stock and income through the get_status service.
#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "cashier_system/srv/get_status.hpp"

using cashier_system::srv::GetStatus;
using namespace std::chrono_literals;

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("status_node");
  auto client = node->create_client<GetStatus>("get_status");

  std::cout << "Press Enter to view status, 'q' to quit." << std::endl;
  std::string line;
  while (rclcpp::ok() && std::getline(std::cin, line) && line != "q") {
    if (!client->wait_for_service(2s)) {
      std::cout << "Inventory node not available." << std::endl;
      continue;
    }
    auto future = client->async_send_request(std::make_shared<GetStatus::Request>());
    if (rclcpp::spin_until_future_complete(node, future, 2s) !=
      rclcpp::FutureReturnCode::SUCCESS)
    {
      client->remove_pending_request(future);
      std::cout << "Request failed." << std::endl;
      continue;
    }
    const auto s = future.get()->status;
    std::printf("\n%-10s %10s %8s\n", "Item", "Price", "Stock");
    for (size_t i = 0; i < s.names.size(); ++i) {
      std::printf("%-10s %10.2f %8ld\n", s.names[i].c_str(), s.prices[i], s.stock[i]);
    }
    std::printf("Bills accepted: %u | Income: Rs %.2f\n\n", s.bills_processed, s.income);
    std::fflush(stdout);
  }

  rclcpp::shutdown();
  return 0;
}
