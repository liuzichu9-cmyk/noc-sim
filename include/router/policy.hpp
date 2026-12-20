#pragma once

#include "core/flit.hpp"
#include "core/types.hpp"
#include <span>

namespace noc {

// 路由计算接口（无状态，便于复用）
class IRoutingAlgorithm {
public:
    virtual ~IRoutingAlgorithm() = default;

    // 根据当前节点坐标、目的节点坐标和输入端口，计算输出方向
    virtual Direction compute_route(Coord current, Coord dst, Direction in_port) const = 0;
};

// 仲裁器接口（针对单个输出端口的多个输入请求）
class IArbiter {
public:
    virtual ~IArbiter() = default;

    // requests[i] == true 表示输入端口 i 正在请求该输出端口
    // 返回获胜的输入端口索引；若无请求返回 -1
    virtual int arbitrate(std::span<const bool> requests) = 0;

    // 当获胜者成功发送 Flit 后更新内部优先级状态（如 Round-Robin 指针）
    virtual void on_grant(int winner_port) = 0;
};

} // namespace noc