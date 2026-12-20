#pragma once

#include "core/flit.hpp"
#include "core/types.hpp"
#include "router/policy.hpp"

#include <array>
#include <deque>
#include <memory>
#include <optional>

namespace noc {

struct RouterConfig {
    std::size_t input_buffer_depth = 4; // 每个输入端口 FIFO 深度（flits）
    std::size_t mesh_width = 2;
    std::size_t mesh_height = 2;
};

class Router {
public:
    static constexpr std::size_t kNumPorts = static_cast<std::size_t>(Direction::kCount);

    Router(NodeId id,
           Coord coord,
           RouterConfig config,
           std::shared_ptr<IRoutingAlgorithm> routing_algo);

    // --- 拓扑连接（由 TopologyBuilder 调用） ---
    void connect_neighbor(Direction out_dir, Router* neighbor);

    // --- 两阶段周期推进（由 SimulationEngine 调用） ---
    // Phase 1: 仅读取本周期初的状态，执行路由计算、仲裁，并将输出放入暂存槽
    void evaluate(Cycle current_cycle);

    // Phase 2: 提交状态变更，将 Flit 推送到邻居的 next_in_flits，并回收 Credit
    void update(Cycle current_cycle);

    // --- 注入 / 弹出接口（供 Network Interface 调用） ---
    bool can_inject() const noexcept;
    bool inject_flit(const Flit& flit);
    std::optional<Flit> eject_flit();

    // --- 供邻居推送数据与流控（Phase 2 调用） ---
    void push_incoming_flit(Direction in_dir, const Flit& flit);
    void return_credit(Direction out_dir);

    // --- 状态查询与守恒律检查 ---
    NodeId id() const noexcept { return id_; }
    Coord coord() const noexcept { return coord_; }
    std::size_t buffered_flit_count() const noexcept;

private:
    struct InputPort {
        std::deque<Flit> buffer;
        std::optional<Direction> locked_out_port; // Wormhole 锁定状态：Head 锁定，Tail 释放
        std::optional<Flit> pending_in_flit;      // Phase 2 才正式压入 buffer
    };

    struct OutputPort {
        Router* neighbor = nullptr;
        int credits = 0;                          // 下游剩余 buffer 空位
        int pending_credit_returns = 0;           // Phase 2 才正式加回 credits
        std::optional<Flit> pending_out_flit;     // Phase 1 仲裁选出的待发 flit
    };

    NodeId id_;
    Coord coord_;
    RouterConfig config_;
    std::shared_ptr<IRoutingAlgorithm> routing_algo_;

    std::array<InputPort, kNumPorts> in_ports_;
    std::array<OutputPort, kNumPorts> out_ports_;
    std::array<std::unique_ptr<IArbiter>, kNumPorts> arbiters_;
};

} // namespace noc