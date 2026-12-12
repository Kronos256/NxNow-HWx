#pragma once

#include <atomic>

namespace nxnow::video
{
// Frame pacing trades latency for smoothness in the ready-picture queue. A
// 2-deep backlog is usually a transient decode/network burst that the next
// display gap drains; the longer it is held, the fewer pictures are dropped,
// at the cost of showing them later.
//
//   0 = Off      (default): trim a 2-deep backlog quickly (lowest latency).
//   1 = Balanced: hold a 2-deep backlog ~250 ms before trimming.
//   2 = Smooth:   hold a 2-deep backlog ~500 ms before trimming.
//   3 = Lowest latency: show the newest picture each frame, dropping older
//                 unpresented ones (the Luna client's mailbox model).
//   4 = Lazy mailbox: drop only stale pictures, so fresh bursts stay in order.
//
// A 3-deep backlog is always trimmed promptly (real latency).
inline std::atomic<int>& FramePacingState()
{
    static std::atomic<int> level {0};
    return level;
}

inline int FramePacingLevel()
{
    return FramePacingState().load(std::memory_order_relaxed);
}

inline void SetFramePacingLevel(int level)
{
    FramePacingState().store(level, std::memory_order_relaxed);
}
} // namespace nxnow::video
