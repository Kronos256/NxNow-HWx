#pragma once

#include <atomic>

namespace nxnow::video
{
// The ready-picture queue has two ways to live with a display that is not
// exactly locked to the stream's frame rate:
//
//  - Low latency (default): trim a backlog by dropping ONE picture once it has
//    lasted long enough. The queue stays shallow, but on a 60 Hz panel the
//    dropped picture shows as a skipped frame every second or so, which reads
//    as stutter. This is Moonlight's "prefer lowest latency" option.
//
//  - Smooth pacing: never drop a decoded picture to catch up. Extra pictures
//    are held (the queue capacity still bounds the worst case), so every
//    picture is shown once. Costs roughly one frame of latency. This is
//    Moonlight's "prefer smoothest video" option.
//
// The setting is applied at session start (see webrtc/session.cpp).
inline std::atomic<bool>& SmoothPacingState()
{
    static std::atomic<bool> enabled {false};
    return enabled;
}

inline bool SmoothPacingEnabled()
{
    return SmoothPacingState().load(std::memory_order_relaxed);
}

inline void SetSmoothPacingEnabled(bool enabled)
{
    SmoothPacingState().store(enabled, std::memory_order_relaxed);
}
} // namespace nxnow::video
