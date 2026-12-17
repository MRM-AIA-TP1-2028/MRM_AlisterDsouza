# ROS 2 Chatroom (C++ only)

## Task description

Build a shared chatroom using ROS 2 Jazzy. At least three users must connect as separate ROS nodes, send messages, and receive messages sent by every other connected user. The application implementation is written in C++ while the launch file is in XML.

## Approach

The package uses a person-person publish/subscribe design. Every user runs one instance of the `chat_user` C++ node. Each instance:

1. Publishes its outgoing messages to `/chatroom/messages`.
2. Subscribes to `/chatroom/messages` to receive messages from all users, including its own published messages.
3. Prefixes each message with the configured user name.

Because all three clients use the same topic, ROS 2 delivers each published message to every connected subscriber. The launch file starts three distinct nodes named `alice`, `bob`, and `charlie`. It sends one demonstration message from each node so the three-way communication can be verified immediately.


## ROS topics published

| Topic                | Message type          | Publisher(s)                                | Subscribers       |
| `/chatroom/messages` | `std_msgs/msg/String` | Alice, Bob, Charlie (each `chat_user` node) | Alice, Bob, Charlie (each `chat_user` node)|

All clients both publish and subscribe to the same topic.

## ROS messages and services used

- **Message:** `std_msgs/msg/String` is used for chat text.
- **Services:** No custom or standard services are required. The task is naturally implemented with a ROS 2 topic because messages must be broadcast to all connected users.
- **Custom interfaces:** None. Using the standard `String` message keeps the package small while meeting the broadcast requirement.

## RQT Graph

The graph below demonstrates three independent ROS 2
nodes communicating through the shared topic.

![RQT Graph](docs/rqt_graph.png)

### Communication topology

```mermaid
graph LR
    Alice[alice node] -->|publishes| Topic[/chatroom/messages/]
    Bob[bob node] -->|publishes| Topic
    Charlie[charlie node] -->|publishes| Topic

    Topic -->|subscribes| Alice
    Topic -->|subscribes| Bob
    Topic -->|subscribes| Charlie

## YouTube demonstration video

Record the three nodes running, show `ros2 node list`, and send at least one message from each interactive terminal so that all three clients visibly receive it.

Youtube URL:

https://youtu.be/UY1mzilXRVk