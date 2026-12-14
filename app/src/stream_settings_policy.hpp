#pragma once

#include "stream_settings.hpp"
#include "video_quality_policy.hpp"

#include <array>

namespace nxnow::settings
{

inline void ApplyVideoPreset(StreamSettings& value, const StreamSettings& preset)
{
    value.preset_id = preset.preset_id;
    value.label = preset.label;
    value.width = preset.width;
    value.height = preset.height;
    value.fps = preset.fps;
    value.bitrate_kbps = preset.bitrate_kbps;
    value.codec = preset.codec;
}

inline void MarkCustom(StreamSettings& value)
{
    value.preset_id = "custom";
    value.label = "Custom";
}

inline void CycleResolution(StreamSettings& value)
{
#if defined(PLATFORM_KNULLI)
    // 540p -> 720p -> 1080p -> 540p.
    if (value.height >= 1080)
    {
        value.width = 960;
        value.height = 540;
    }
    else if (value.height >= 720)
    {
        value.width = 1920;
        value.height = 1080;
    }
    else
    {
        value.width = 1280;
        value.height = 720;
    }
#else
    if (value.height >= 1080)
    {
        value.width = 1280;
        value.height = 720;
    }
    else
    {
        value.width = 1920;
        value.height = 1080;
    }
#endif
    MarkCustom(value);
}

inline void CycleFrameRate(StreamSettings& value)
{
    value.fps = value.fps >= 60 ? 30 : 60;
    MarkCustom(value);
}

inline void CycleBitrate(StreamSettings& value)
{
#if defined(PLATFORM_KNULLI)
    constexpr std::array<int, 7> bitrates {3000, 5000, 8000, 12000, 16000, 20000, 25000};
#else
    constexpr std::array<int, 5> bitrates {8000, 12000, 16000, 20000, 25000};
#endif
    int next = bitrates.front();
    for (int bitrate : bitrates)
    {
        if (bitrate > value.bitrate_kbps)
        {
            next = bitrate;
            break;
        }
    }
    value.bitrate_kbps = next;
    MarkCustom(value);
}

inline void CycleVideoBackend(StreamSettings& value)
{
    if (value.video_backend == "Auto")
        value.video_backend = "NVDEC";
    else if (value.video_backend == "NVDEC")
        value.video_backend = "Software";
    else
        value.video_backend = "Auto";
}

inline void CycleImageQuality(StreamSettings& value)
{
    value.image_quality_mode = video::NextQualityMode(value.image_quality_mode);
}

} // namespace nxnow::settings
