# 2D Mesh NoC 周期精确仿真器架构规范 (ARCHITECTURE.md)

## 1. 项目目标与技术栈
- **语言标准**：C++20（禁止使用 C++23 特性及编译器私有扩展）
- **构建系统**：CMake >= 3.20
- **测试框架**：GoogleTest（所有核心模块均需附带单元测试）
- **建模精度**：Cycle-Accurate（周期精确）2D Mesh 片上网络
- **MVP 范围**：Wormhole 交换 + 单一输入 FIFO（VC 固定为 0，预留 `VcId` 扩展位）+ XY 路由 + Round-Robin 仲裁 + Credit-based 流控

## 2. 目录与命名规范
- `include/core/`：基础强类型、`Flit`、`Packet` 与仿真主循环引擎
- `include/router/`：路由策略、仲裁策略与 `Router` 微架构
- `include/topology/`：2D Mesh 等拓扑构建器（后续阶段）
- `include/traffic/`：流量生成器与 NI（后续阶段）
- `include/stats/`：延迟、吞吐量与利用率统计（后续阶段）
- `src/`：与 `include/` 一一对应的 `.cpp` 实现文件
- `tests/`：GoogleTest 单元测试，命名格式 `test_<module>.cpp`
- **命名约定**：
  - 命名空间：`noc`
  - 类型 / 类 / 枚举：`PascalCase`（枚举值使用 `kPascalCase`，如 `Direction::kNorth`）
  - 函数 / 方法 / 局部变量：`snake_case`
  - 类私有成员变量：`snake_case_`（结尾加下划线）

## 3. 核心设计不变量（AI 生成代码时必须严格遵守）
1. **Packet 与 Flit 分离**
   - `Packet` 仅用于元数据与端到端统计（`create_cycle`、`inject_cycle`、`eject_cycle`）。
   - `Flit` 仅保留路由与流控所需的最小热数据（`id`、`packet_id`、`type`、`src`、`dst`、`vc_id`、`inject_cycle`、`hop_count`）。
2. **双阶段时钟推进（Two-phase Tick）**
   - 每个周期必须先对**所有** `Router` 调用 `evaluate(current_cycle)`，再对**所有** `Router` 调用 `update(current_cycle)`。
   - `evaluate()` 只读取本周期初的状态并将待发送 Flit 写入 `pending_out_flit`；`update()` 负责将 `pending_in_flit` 压入 `buffer` 并回收 `pending_credit_returns`。
   - 严禁出现 Zero-Cycle Fall-through（同一周期内穿过两跳路由器）。
3. **Wormhole 锁定规则**
   - 仅当 `flit.is_head()` 时调用 `IRoutingAlgorithm::compute_route()` 并写入 `InputPort::locked_out_port`。
   - 后续 Body/Tail Flit 必须沿用 `locked_out_port`，仅当 `flit.is_tail()` 成功发送后，才将 `locked_out_port` 重置为 `std::nullopt`。
4. **策略解耦**
   - 路由与仲裁必须通过 `IRoutingAlgorithm` 与 `IArbiter` 纯虚接口注入，严禁在 `Router` 内部硬编码特定路由或仲裁算法。
5. **守恒律与边界断言**
   - 任何端口的 `credits` 必须在 `[0, input_buffer_depth]` 范围内。
   - 仿真结束时必须满足：`注入总 Flit 数 == 弹出总 Flit 数 + 所有 Router 中 buffered_flit_count() 之和`。