#pragma once

#include <array>
#include <atomic>
#include <string>

namespace nxnow::video
{

// How the picture fills the screen when their shapes differ (a 16:9 stream
// on a handheld's 4:3 screen):
// - Fit: the whole picture, with black bars;
// - Stretch: the whole screen, the picture stretched to it;
// - Zoom: the whole screen, the picture kept in shape and its edges cut.
enum class PictureFit
{
    Fit,
    Stretch,
    Zoom,
};

inline PictureFit ParsePictureFit(const std::string& value)
{
    if (value == "stretch")
        return PictureFit::Stretch;
    if (value == "zoom")
        return PictureFit::Zoom;
    return PictureFit::Fit;
}

// The stream sets it when it starts; the renderer reads it every frame.
inline std::atomic<int> g_picture_fit {static_cast<int>(PictureFit::Fit)};

inline void SetPictureFit(PictureFit fit)
{
    g_picture_fit.store(static_cast<int>(fit), std::memory_order_relaxed);
}

inline PictureFit CurrentPictureFit()
{
    return static_cast<PictureFit>(g_picture_fit.load(std::memory_order_relaxed));
}

// The video shaders' uv_data: texture position = (screen position - xy) * zw,
// both from 0 to 1; outside 0..1 the shader draws black.
inline std::array<float, 4> PictureUv(float frame_width, float frame_height, float screen_width,
                                      float screen_height, PictureFit fit)
{
    if (fit == PictureFit::Stretch || frame_width <= 0.0f || frame_height <= 0.0f ||
        screen_width <= 0.0f || screen_height <= 0.0f)
        return {0.0f, 0.0f, 1.0f, 1.0f};
    const float frame_aspect = frame_height / frame_width;
    const float screen_aspect = screen_height / screen_width;
    if (frame_aspect > screen_aspect)
    {
        // Taller than the screen: bars at the sides, or the top and bottom cut.
        const float m = frame_aspect / screen_aspect;
        if (fit == PictureFit::Zoom)
            return {0.0f, 0.5f - 0.5f * m, 1.0f, 1.0f / m};
        return {0.5f - 0.5f / m, 0.0f, m, 1.0f};
    }
    // Wider than the screen: bars above and below, or the sides cut.
    const float m = screen_aspect / frame_aspect;
    if (fit == PictureFit::Zoom)
        return {0.5f - 0.5f * m, 0.0f, 1.0f / m, 1.0f};
    return {0.0f, 0.5f - 0.5f / m, 1.0f, m};
}

} // namespace nxnow::video
