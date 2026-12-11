#pragma once

#include <atomic>

namespace nxnow::video
{
// The RK3566 renderer imports the VPU's dma-buf into an EGL external texture.
// If that ever fails, the decoder goes back to copying the frames to memory
// for the rest of the session (the software-visible path).
inline std::atomic<bool>& ZeroCopyState()
{
    static std::atomic<bool> enabled {true};
    return enabled;
}

inline bool ZeroCopyEnabled()
{
    return ZeroCopyState().load(std::memory_order_relaxed);
}

inline void SetZeroCopyEnabled(bool enabled)
{
    ZeroCopyState().store(enabled, std::memory_order_relaxed);
}

inline void DisableZeroCopy()
{
    ZeroCopyState().store(false, std::memory_order_relaxed);
}
} // namespace nxnow::video