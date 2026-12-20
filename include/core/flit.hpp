#pragma once

#include "core/types.hpp"
#include <cstddef>

namespace noc {

struct Packet {
    PacketId id = 0;
    NodeId src = 0;
    NodeId dst = 0;
    std::size_t flit_count = 0;

    // 统计时间戳（用于计算端到端延迟与排队延迟）
    Cycle create_cycle = 0;   // 在 Traffic Generator 中生成
    Cycle inject_cycle = 0;   // Head Flit 离开 NI 进入首个 Router
    Cycle eject_cycle = 0;    // Tail Flit 离开目标 Router 被 NI 接收
};

struct Flit {
    FlitId id = 0;
    PacketId packet_id = 0;
    FlitType type = FlitType::kHeadTail;

    // 路由关键信息（Wormhole 中 Head 决定路径，后续 Body/Tail 沿用同一输出端口）
    NodeId src = 0;
    NodeId dst = 0;
    VcId vc_id = 0;           // MVP 阶段固定为 0，为后续扩展 VC 预留

    // 链路与调试追踪
    Cycle inject_cycle = 0;   // 用于快速计算单个 Flit 延迟
    uint32_t hop_count = 0;   // 每经过一个 Router 自增

    bool is_head() const noexcept {
        return type == FlitType::kHead || type == FlitType::kHeadTail;
    }
    bool is_tail() const noexcept {
        return type == FlitType::kTail || type == FlitType::kHeadTail;
    }
};

} // namespace noc