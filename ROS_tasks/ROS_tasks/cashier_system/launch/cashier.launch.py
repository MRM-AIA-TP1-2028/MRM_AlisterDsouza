# Starts the inventory node with its parameters.
# billing_node and status_node read the keyboard, so run each in its own terminal.
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('cashier_system'), 'config', 'inventory.yaml')
    return LaunchDescription([
        Node(package='cashier_system', executable='inventory_node',
             parameters=[config], output='screen'),
    ])
