#include "video_picture_fit.hpp"
#include "input/TouchMapping.hpp"

#include <cmath>
#include <cstdio>

namespace
{

int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

bool Near(float a, float b)
{
    return std::fabs(a - b) < 1e-4f;
}

// The texture position the shader samples at a screen position (0..1).
float Sample(float screen, float offset, float scale)
{
    return (screen - offset) * scale;
}

}

using nxnow::video::PictureFit;
using nxnow::video::PictureUv;

int main()
{
    Check(nxnow::video::ParsePictureFit("stretch") == PictureFit::Stretch, "stretch parses");
    Check(nxnow::video::ParsePictureFit("zoom") == PictureFit::Zoom, "zoom parses");
    Check(nxnow::video::ParsePictureFit("anything") == PictureFit::Fit, "anything else fits");

    // A 960 x 540 stream on the H700's 640 x 480 screen.
    const auto fit = PictureUv(960, 540, 640, 480, PictureFit::Fit);
    Check(Near(Sample(0.0f, fit[0], fit[2]), 0.0f) && Near(Sample(1.0f, fit[0], fit[2]), 1.0f),
          "fit: the whole width shows");
    Check(Near(Sample(0.125f, fit[1], fit[3]), 0.0f) && Near(Sample(0.875f, fit[1], fit[3]), 1.0f),
          "fit: the picture takes the middle 75 % of the height (black bars)");

    const auto stretch = PictureUv(960, 540, 640, 480, PictureFit::Stretch);
    Check(stretch[0] == 0.0f && stretch[1] == 0.0f && stretch[2] == 1.0f && stretch[3] == 1.0f,
          "stretch: the picture covers the screen");

    const auto zoom = PictureUv(960, 540, 640, 480, PictureFit::Zoom);
    Check(Near(Sample(0.0f, zoom[1], zoom[3]), 0.0f) && Near(Sample(1.0f, zoom[1], zoom[3]), 1.0f),
          "zoom: the whole height shows");
    Check(Near(Sample(0.0f, zoom[0], zoom[2]), 0.125f) && Near(Sample(1.0f, zoom[0], zoom[2]), 0.875f),
          "zoom: the sides are cut, 12.5 % each");

    // A picture taller than the screen: bars at the sides, or top and bottom cut.
    const auto tall_fit = PictureUv(640, 480, 1920, 1080, PictureFit::Fit);
    Check(Near(Sample(0.125f, tall_fit[0], tall_fit[2]), 0.0f) &&
              Near(Sample(0.875f, tall_fit[0], tall_fit[2]), 1.0f),
          "fit: a 4:3 picture on a 16:9 screen has bars at the sides");
    const auto tall_zoom = PictureUv(640, 480, 1920, 1080, PictureFit::Zoom);
    Check(Near(Sample(0.0f, tall_zoom[1], tall_zoom[3]), 0.125f) &&
              Near(Sample(1.0f, tall_zoom[1], tall_zoom[3]), 0.875f),
          "zoom: a 4:3 picture on a 16:9 screen loses its top and bottom");

    // A finger lands where the picture is drawn: 1280 x 720 stream, 640 x 480 view.
    using nxnow::input::MapTouchToStream;
    const auto fit_top = MapTouchToStream(320, 60, 0, 0, 640, 480, 1280, 720, PictureFit::Fit);
    Check(Near(fit_top.x, 640.0f) && Near(fit_top.y, 0.0f), "fit: the picture's top edge is 60 px down");
    const auto stretch_top = MapTouchToStream(320, 0, 0, 0, 640, 480, 1280, 720, PictureFit::Stretch);
    Check(Near(stretch_top.x, 640.0f) && Near(stretch_top.y, 0.0f), "stretch: the top of the screen");
    const auto stretch_mid = MapTouchToStream(160, 240, 0, 0, 640, 480, 1280, 720, PictureFit::Stretch);
    Check(Near(stretch_mid.x, 320.0f) && Near(stretch_mid.y, 360.0f), "stretch: a quarter across");
    const auto zoom_left = MapTouchToStream(0, 240, 0, 0, 640, 480, 1280, 720, PictureFit::Zoom);
    Check(Near(zoom_left.x, 160.0f) && Near(zoom_left.y, 360.0f), "zoom: the left edge is 12.5 % in");

    nxnow::video::SetPictureFit(PictureFit::Zoom);
    Check(nxnow::video::CurrentPictureFit() == PictureFit::Zoom, "the stream's choice is kept");

    if (failures == 0)
        std::puts("video picture fit: ok");
    return failures == 0 ? 0 : 1;
}
