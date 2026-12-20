#pragma once

#include <cstdint>
#include <ostream>

namespace noc {

using Cycle = uint64_t;
using NodeId = uint32_t;
using PacketId = uint64_t;
using FlitId = uint64_t;
using VcId = uint8_t;

enum class Direction : uint8_t {
    kLocal = 0,
    kNorth = 1,
    kSouth = 2,
    kEast  = 3,
    kWest  = 4,
    kCount = 5
};

enum class FlitType : uint8_t {
    kHead,
    kBody,
    kTail,
    kHeadTail // 单 Flit 包（MVP 阶段调试非常有用）
};

struct Coord {
    int x = 0;
    int y = 0;

    bool operator==(const Coord&) const = default;
};

} // namespace noc