# 构建、运行与验收

## 本地构建与测试

需要支持 C++17 的编译器、CMake 3.16 或更新版本和 Python 3。以下命令在仓库根目录执行。

```bash
cmake -S . -B build
cmake --build build
./build/public_tests
./build/core_demo
python3 tools/validate_structure.py
```

公开测试应输出 `PUBLIC 2/2`，结构检查应输出 `Structure OK`。`core_demo` 会输出版本号以及成功派单和完成的审计记录。也可以执行 `tools/check.sh` 一次性构建并运行 CTest。

## Q4 调试程序

```bash
./build/debug_task
```

修复前的输出是 `S1 no -1 yes 0`。修复后的输出应为 `S1 no 5 yes 0`。第三项是 O2 被拒绝后 S2 的剩余库存。事件顺序、缺陷原因和边界验证见 [DESIGN.md](DESIGN.md#q4-调试证据)。

## ROS 2 构建与运行

在 Ubuntu 24.04 的 Bash 终端中使用 ROS 2 Jazzy Base、`colcon` 和 C++ 构建工具。安装方法见 [ROS 2 Jazzy 官方安装文档](https://docs.ros.org/en/jazzy/Installation/Ubuntu-Install-Debs.html)。从仓库根目录执行以下命令。

```bash
source /opt/ros/jazzy/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch warehouse_dispatch warehouse_demo.launch.py
```

模拟节点向 `/warehouse_events` 发送字符串，调度节点在终端打印并向 `/dispatch_results` 发布对应结果。两条话题的消息类型都是 `std_msgs/msg/String`。

| 顺序 | `/warehouse_events` 输入 | `/dispatch_results` 预期输出 |
| --- | --- | --- |
| 1 | `ORDER O1 SKU-A 1` | `ACCEPT O1 S1` |
| 2 | `ORDER O2 SKU-A 1` | `ACCEPT O2 S2` |
| 3 | `ORDER O3 SKU-A 2` | `REJECT O3` |
| 4 | `COMPLETE O1` | `COMPLETE O1` |
| 5 | `ORDER O4 SKU-A 3` | `REJECT O4` |
| 6 | `WAIT 1` | `WAITED 1` |

发布完六条事件后，两个节点应自行结束，`ros2 launch` 应返回命令行。需要核对话题消息时，在启动演示前从另一个已加载 Jazzy 环境的终端执行 `ros2 topic echo /dispatch_results std_msgs/msg/String`。

在 Ubuntu 24.04.5 LTS 和 ROS 2 Jazzy 上，实测 `colcon build --symlink-install` 成功，终端与话题的六条结果均与上表一致，两个节点退出后进程无残留。

## 课程模板中的已知问题

- CI 的逐题摘要搜索 `aim_oop_core`，而 ROS 2 模板将同一组核心源文件编译为 `warehouse_core`。摘要因此可能显示 Q2 待完成。用上面的 Jazzy 命令可以独立验证演示结果。
- 模板调度节点用 `std::stoi` 解析数量，未检查是否消费了整个字段。实测 `ORDER O-BAD SKU-A 1xyz` 被当成数量 1，结果为 `ACCEPT O-BAD S1`。完整字段校验需在 ROS 消息解析层进行，该源文件位于课程允许修改范围之外。

## 故障排查

- 如果找不到 `ros2`，执行 `test -r /opt/ros/jazzy/setup.bash`，然后 `source /opt/ros/jazzy/setup.bash` 和 `command -v ros2`。如果环境文件不存在，先安装 Jazzy Base。若找不到 `colcon`，检查是否已安装 `python3-colcon-common-extensions`。
- 如果启动时提示找不到 `warehouse_dispatch`，在 `ros2_ws` 下检查 `colcon list` 是否列出该包。构建成功后执行 `source install/setup.bash`，再用 `ros2 pkg prefix warehouse_dispatch` 核对工作区是否已加载。
- 如果启动后没有自动退出，在另一终端加载同一 Jazzy 环境，执行 `ros2 node list` 和 `ros2 topic info -v /warehouse_events`。重新演示前可用 `ros2 topic echo /warehouse_events std_msgs/msg/String` 观察是否收到最后的 `WAIT 1`，并确认两个终端使用同一个 `ROS_DOMAIN_ID`。执行 `pgrep -af 'lib/warehouse_dispatch/(dispatcher|simulator)'` 可以检查是否有节点进程仍在运行。
