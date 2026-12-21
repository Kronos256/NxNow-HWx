// Built with -DPLATFORM_KNULLI -DNXNOW_MOBILE: the handheld's video profiles.
#include "app_paths.hpp"
#include "stream_settings.hpp"
#include "stream_settings_policy.hpp"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

namespace
{

std::string home;
int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

void WriteSettings(const std::string& body)
{
    std::ofstream file(home + "/stream_settings.json");
    file << body;
    file.close();
    assert(file.good());
}

}

namespace nxnow
{

const std::string& AppHomePath()
{
    return home;
}

void PrepareAppStorage()
{
    std::filesystem::create_directories(home);
}

}

int main()
{
    std::string pattern =
        (std::filesystem::temp_directory_path() / "nxnow-knulli-XXXXXX").string();
    char* directory = mkdtemp(pattern.data());
    assert(directory);
    home = directory;

    const auto& presets = nxnow::StreamPresets();
    Check(presets.size() == 5 && presets.front().height == 540 && presets.back().height == 1080,
          "Knulli offers 540p first and still 1080p last");

    const auto fresh = nxnow::LoadStreamSettings();
    Check(fresh.preset_id == "handheld" && fresh.width == 960 && fresh.height == 540 &&
              fresh.fps == 30 && fresh.bitrate_kbps == 5000,
          "a new Knulli install starts at 540p 30 FPS");
    const nxnow::StreamSettings defaults;
    Check(defaults.preset_id == fresh.preset_id && defaults.height == fresh.height,
          "struct defaults match the default preset");

    WriteSettings(R"({"preset_id":"quality","label":"Quality","width":1920,"height":1080,)"
                  R"("fps":60,"bitrate_kbps":20000,"mobile_profile_version":1})");
    const auto migrated = nxnow::LoadStreamSettings();
    Check(migrated.preset_id == "handheld" && migrated.height == 540 && migrated.fps == 30,
          "the first build's 1080p default moves once to 540p");

    WriteSettings(R"({"preset_id":"quality","label":"Quality","width":1920,"height":1080,)"
                  R"("fps":60,"bitrate_kbps":20000,"mobile_profile_version":1,)"
                  R"("knulli_profile_version":1})");
    const auto kept = nxnow::LoadStreamSettings();
    Check(kept.preset_id == "quality" && kept.height == 1080 && kept.fps == 60,
          "1080p chosen in this version is kept");

    for (const auto& preset : nxnow::StreamPresets())
    {
        Check(nxnow::SaveStreamSettings(preset), "each Knulli preset saves");
        const auto loaded = nxnow::LoadStreamSettings();
        Check(loaded.preset_id == preset.preset_id && loaded.width == preset.width &&
                  loaded.height == preset.height && loaded.fps == preset.fps &&
                  loaded.bitrate_kbps == preset.bitrate_kbps,
              "Knulli presets round trip unchanged");
    }

    nxnow::StreamSettings cycled = fresh;
    nxnow::settings::CycleResolution(cycled);
    Check(cycled.width == 1280 && cycled.height == 720, "540p cycles to 720p");
    nxnow::settings::CycleResolution(cycled);
    Check(cycled.width == 1920 && cycled.height == 1080, "720p cycles to 1080p");
    nxnow::settings::CycleResolution(cycled);
    Check(cycled.width == 960 && cycled.height == 540, "1080p cycles back to 540p");
    cycled.bitrate_kbps = 25000;
    nxnow::settings::CycleBitrate(cycled);
    Check(cycled.bitrate_kbps == 3000, "the Knulli bitrate cycle wraps to 3 Mbps");

    std::filesystem::remove_all(home);
    if (failures == 0)
        std::puts("knulli stream presets: ok");
    return failures == 0 ? 0 : 1;
}
