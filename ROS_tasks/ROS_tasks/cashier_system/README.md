# cashier_system

## Task
A ROS2 (C++) billing workflow: bills are created from user input, inventory and income are updated from those bills, and the current state can be viewed at any time.

## Approach
| Node | Role |
|---|---|
| `billing_node` | Reads items and quantities, publishes a bill, prints the result |
| `inventory_node` | Holds stock, prices and income; validates and applies bills |
| `status_node` | Requests and prints the current state |

- **Single source of truth:** only `inventory_node` changes the state, so the nodes cannot disagree.
- **All-or-nothing bills:** every line is checked before anything changes. Repeated items are added together first.
- **Parameters:** the starting items, prices, stock and low-stock threshold come from `config/inventory.yaml`.
- **Late joiners:** `/inventory_status` uses transient-local QoS, so a node started later still gets the latest state.

Stock and income are held in memory and reset when `inventory_node` restarts.

## Topics
| Topic | Type | Publisher | Subscriber |
|---|---|---|---|
| `/bills` | `cashier_system/msg/Bill` | `billing_node` | `inventory_node` |
| `/bill_result` | `cashier_system/msg/BillResult` | `inventory_node` | `billing_node` |
| `/inventory_status` | `cashier_system/msg/SystemStatus` | `inventory_node` | `billing_node` |

## Messages and services
| Interface | Fields |
|---|---|
| `msg/BillItem` | `name`, `quantity` |
| `msg/Bill` | `bill_id`, `items[]` |
| `msg/BillResult` | `bill_id`, `accepted`, `total`, `message` |
| `msg/SystemStatus` | `names[]`, `prices[]`, `stock[]`, `income`, `bills_processed`, `last_bill_id` |
| `srv/GetStatus` (`/get_status`) | empty request; response is a `SystemStatus` |

## Build and run
From the workspace root (tested on ROS2 Jazzy):

```bash
colcon build --packages-select cashier_system
source install/setup.bash          # in every new terminal

ros2 launch cashier_system cashier.launch.py   # terminal 1
ros2 run cashier_system billing_node           # terminal 2
ros2 run cashier_system status_node            # terminal 3
```

In the billing terminal:
```
milk 2
bread 1
done
```

## RQT graph
Run `rqt_graph` while all three nodes are running, choose **Nodes/Topics (all)**, save the image as `rqt_graph.png` in this folder.

![RQT graph](rqt_graph.png)

The service does not appear in `rqt_graph`. The overall data flow is:

```mermaid
flowchart LR
  B[billing_node] -- /bills --> I[inventory_node]
  I -- /bill_result --> B
  I -- /inventory_status --> B
  S[status_node] <-. /get_status service .-> I
```

## Demo video
YouTube: _add your link here_
