#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

using namespace std::chrono_literals;

class ChatUser : public rclcpp::Node
{
public:
  ChatUser()
  : Node("chat_user")
  {
    user_name_ = this->declare_parameter<std::string>("user_name", "User");
    interactive_ = this->declare_parameter<bool>("interactive", true);
    demo_message_ = this->declare_parameter<std::string>("demo_message", "");
    demo_delay_ms_ = this->declare_parameter<int>("demo_delay_ms", 1000);

    publisher_ = this->create_publisher<std_msgs::msg::String>(
      "/chatroom/messages", rclcpp::QoS(10));

    subscription_ = this->create_subscription<std_msgs::msg::String>(
      "/chatroom/messages",
      rclcpp::QoS(10),
      [this](const std_msgs::msg::String::SharedPtr message) {
        RCLCPP_INFO(this->get_logger(), "CHAT  %s", message->data.c_str());
      });

    if (!interactive_ && !demo_message_.empty()) {
      const auto delay = std::chrono::milliseconds(demo_delay_ms_ > 0 ? demo_delay_ms_ : 1);
      demo_timer_ = this->create_wall_timer(
        delay,
        [this]() {
          this->send_message(demo_message_);
          demo_timer_->cancel();
        });
    }

    RCLCPP_INFO(
      this->get_logger(), "Connected as %s on /chatroom/messages",
      user_name_.c_str());
  }

  bool interactive() const
  {
    return interactive_;
  }

  void send_message(const std::string & text)
  {
    std_msgs::msg::String message;
    message.data = user_name_ + ": " + text;
    publisher_->publish(message);
    RCLCPP_INFO(this->get_logger(), "SENT  %s", message.data.c_str());
  }

private:
  std::string user_name_;
  std::string demo_message_;
  bool interactive_{true};
  int demo_delay_ms_{1000};

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
  rclcpp::TimerBase::SharedPtr demo_timer_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  auto node = std::make_shared<ChatUser>();
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);

  std::thread executor_thread([&executor]() {
    executor.spin();
  });

  if (node->interactive()) {
    RCLCPP_INFO(node->get_logger(), "Type a message and press Enter. Type /exit to leave.");
    std::string line;
    while (rclcpp::ok() && std::getline(std::cin, line)) {
      if (line == "/exit") {
        break;
      }
      if (!line.empty()) {
        node->send_message(line);
      }
    }
    if (rclcpp::ok()) {
      rclcpp::shutdown();
    }
  }

  executor_thread.join();

  if (rclcpp::ok()) {
    rclcpp::shutdown();
  }

  return 0;
}
