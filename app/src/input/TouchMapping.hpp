#pragma once

#include "../video_picture_fit.hpp"

#include <algorithm>

namespace nxnow::input {

struct TouchMappedPoint {
    float x = 0.0f;
    float y = 0.0f;
};

inline TouchMappedPoint MapTouchToStream(float touch_x, float touch_y,
                                         float view_x, float view_y,
                                         float view_width, float view_height,
                                         int stream_width, int stream_height,
                                         video::PictureFit fit = video::PictureFit::Fit)
{
    view_width = std::max(1.0f, view_width);
    view_height = std::max(1.0f, view_height);
    stream_width = std::max(1, stream_width);
    stream_height = std::max(1, stream_height);

    float normalized_x = std::clamp((touch_x - view_x) / view_width, 0.0f, 1.0f);
    float normalized_y = std::clamp((touch_y - view_y) / view_height, 0.0f, 1.0f);
    // The same transform as the video shaders: where the picture is drawn
    // (whole, stretched or zoomed, video_picture_fit.hpp).
    const auto uv = video::PictureUv(static_cast<float>(stream_width), static_cast<float>(stream_height),
                                     view_width, view_height, fit);
    normalized_x = (normalized_x - uv[0]) * uv[2];
    normalized_y = (normalized_y - uv[1]) * uv[3];

    return {
        std::clamp(std::clamp(normalized_x, 0.0f, 1.0f) * stream_width,
                   0.0f, static_cast<float>(stream_width - 1)),
        std::clamp(std::clamp(normalized_y, 0.0f, 1.0f) * stream_height,
                   0.0f, static_cast<float>(stream_height - 1)),
    };
}

} // namespace nxnow::input
