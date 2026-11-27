# 核心设计与调试记录

## 命名空间与类职责

| 命名空间 | 主要类型和函数 | 职责 |
| --- | --- | --- |
| `warehouse` | `Order`、`PickStation`、`RobotState`、`Inventory` | `Inventory` 在内部保存站点，负责注册、查询、筛选、扣减和完成。查询返回站点副本。候选按 `std::map` 的站点 ID 顺序产生。 |
| `dispatch` | `DispatchPolicy`、`PriorityPolicy`、`StockPolicy`、`Scheduler` | 策略从只读候选列表中返回站点 ID。`Scheduler` 按校验、筛选、选择、更新、审计的次序派单。`submit_all` 按输入顺序调用 `submit`。 |
| `audit` | `Trace`、`TraceEvent` | 按插入顺序保存事件。派单记录为 `DISPATCH <订单> <站点>`，完成记录为 `COMPLETE <订单> <站点>`。 |
| `app` | `normalize_sku`、`valid_sku`、`valid_station_id`、`valid_order_id` | 处理文本格式。SKU 规范化去掉首尾空白并转成大写。核心接口校验传入值，遇到空值或首尾空白时拒绝。 |

两种策略和调度器都通过 `warehouse` 的公开接口读取或请求更新状态。调度器写入 `audit::Trace`。`warehouse/domain.hpp` 只包含标准库头文件，领域实现通过 `app/cli.hpp` 复用文本校验。审计与文本校验都独立于派单流程。

根目录 CMake 的 `aim_oop_core` 供 `core_demo` 和公开测试链接。ROS 2 模板在独立工作区将同一组核心源文件编译为 `warehouse_core`，调度节点订阅事件并调用 `Scheduler`。`COMPLETE` 事件仅带订单 ID，节点用成功派单时保存的站点 ID 调用 `complete`。核心完成接口要求站点与订单精确匹配，失败原因经 `failure_reason` 返回。

## 策略差异

`priority` 取候选列表首项，即字典序最小的站点。`stock` 取库存最多的站点，库存在最高值并列时选站点 ID 字典序最小的一项。比如初始 `S1=2`、`S2=5`，两站均空闲，订单为 `O1 SKU-A 1`。`priority` 选 `S1`，`stock` 选 `S2`。若两站库存均为 5，`stock` 选 `S1`。

## 状态转换

| 操作 | 库存 | 机器人状态 | 当前订单 ID | 审计轨迹 |
| --- | --- | --- | --- | --- |
| 派单成功 | 选中站点扣减订单数量，最少为 0 | `idle` → `busy` | 记录派单的订单 ID | 追加 `DISPATCH` |
| 完成成功 | 保持扣减后的数量 | `busy` → `idle` | 清空 | 追加 `COMPLETE` |
| 派单失败 | 不变 | 不变 | 不变 | 无新增记录 |
| 重复完成或完成请求不匹配 | 不变 | 不变 | 不变 | 无新增记录 |

## Q4 调试证据

用仓库模板版本 `9ca9389` 编译并运行 `./build/debug_task`，实际输出为 `S1 no -1 yes 0`。内置场景从 `S1=3`、`S2=5` 开始，两站均空闲。依次派 `O1 × 2`、派 `O2 × 6`、完成 `O1`、派 `O3 × 1`。

旧控制器处理 `O2` 时跳过忙碌的 S1，先把 S2 从 5 扣到 -1，再检查库存并拒绝派单，扣减已经发生。修复后 `submit` 先拒绝非正数量，再按字典序寻找第一个空闲站点，并在该站库存不足时立即返回。通过校验后才登记订单、扣减库存并置忙。`O1` 完成后 S1 库存仍为 1，刚好满足 `O3`。重新编译并运行后，实际输出为 `S1 no 5 yes 0`。

### 边界验证记录

在仓库外用 C++17 编译临时驱动，直接调用 `LegacyDispatcher::submit`、`complete`、`stock` 和 `busy` 核对返回值与状态，同时启用 AddressSanitizer 和 UndefinedBehaviorSanitizer。各组从空闲状态初始化。

| 验证项 | 输入 | 预期结果 | 实际结果 |
| --- | --- | --- | --- |
| 首个空闲站库存不足 | `S1=1`、`S2=5`，派 `O1 × 2` | 拒绝，S1 保持 1、S2 保持 5，均空闲 | `insufficient rejected S1=1/idle S2=5/idle` |
| 库存恰好等于数量 | 紧接上一笔失败，派 `O2 × 1` | S1 接受，库存为 0，状态为忙 | `exact accepted S1=0/busy` |
| 跳过忙碌站点 | `S1=3`、`S2=5`，先向 S1 派 `O1 × 1`，再派 `O2 × 2` | 第二笔分给 S2，S1 库存 2、S2 库存 3，均忙 | `busy skipped S1=2/busy S2=3/busy` |
| 全忙与非法数量 | 接上组，两站全忙时派 `O3 × 1`；随后完成 S1，再提交数量 0 和 -1 | 三次均拒绝。S1 完成后保持库存 2、空闲。S2 保持库存 3、忙 | `all busy, zero and negative quantities rejected` |
