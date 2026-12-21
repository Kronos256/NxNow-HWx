#if defined(PLATFORM_KNULLI)

// Knulli (Anbernic H700 handhelds): the functions mobile_platform.hpp
// declares, for a Linux handheld with buttons and no touchscreen.

#include "mobile_platform.hpp"
#include "linux_wifi.hpp"

#include <borealis.hpp>
#include <romfs/romfs.hpp>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace nxnow::mobile
{

namespace
{
// Each missing folder of an absolute path, as "mkdir -p" does.
bool MakeFolders(const std::string& path)
{
    std::size_t slash = 0;
    do
    {
        slash = path.find('/', slash + 1);
        const std::string part = path.substr(0, slash);
        if (mkdir(part.c_str(), 0700) != 0 && errno != EEXIST)
            return false;
    } while (slash != std::string::npos);
    return true;
}

} // namespace

// NXNOW_HOME when the port's script gives one; otherwise ~/.config/nxnow
// (/userdata/system/.config/nxnow on Knulli), which updates keep.
//
// NxNow's paths start with "sdmc:" (the Switch's), relative to the current
// folder. Knulli's card is usually exFAT, which refuses ':' in a name: the
// current folder is then one in memory (/tmp), where "sdmc:" is a link to
// the "sdmc" folder of the data folder, on the card.
bool EnterDataDirectory(std::string& error)
{
    std::string path;
    if (const char* home = std::getenv("NXNOW_HOME"); home && *home == '/')
        path = home;
    else
    {
        const char* user_home = std::getenv("HOME");
        path = std::string(user_home && *user_home == '/' ? user_home : "/userdata/system") + "/.config/nxnow";
    }
    const std::string data = path + "/sdmc";
    // The first Knulli build kept its data in "sdmc:" (on a card that allows it).
    struct stat old {};
    if (stat((path + "/sdmc:").c_str(), &old) == 0 && S_ISDIR(old.st_mode) && access(data.c_str(), F_OK) != 0)
        rename((path + "/sdmc:").c_str(), data.c_str());
    if (!MakeFolders(data))
    {
        error = "cannot create the data folder " + data + ": " + std::strerror(errno);
        return false;
    }

    const std::string run = "/tmp/nxnow";
    if (MakeFolders(run) && chdir(run.c_str()) == 0)
    {
        char target[4096];
        const ssize_t length = readlink("sdmc:", target, sizeof(target) - 1);
        const bool linked = length > 0 && std::string(target, static_cast<std::size_t>(length)) == data;
        if (!linked)
        {
            unlink("sdmc:");
            if (symlink(data.c_str(), "sdmc:") != 0)
                std::fprintf(stderr, "nxnow: link /tmp/nxnow/sdmc: failed: %s\n", std::strerror(errno));
        }
        struct stat info {};
        if (stat("sdmc:", &info) == 0 && S_ISDIR(info.st_mode) && access("sdmc:", W_OK) == 0)
        {
            std::fprintf(stderr, "nxnow: data in %s (through /tmp/nxnow/sdmc:)\n", data.c_str());
            return true;
        }
    }

    // No /tmp: "sdmc:" in the data folder itself, where the card allows ':'.
    if (chdir(path.c_str()) != 0)
    {
        error = "cannot enter the data folder " + path + ": " + std::strerror(errno);
        return false;
    }
    if (mkdir("sdmc:", 0700) != 0 && errno != EEXIST)
    {
        error = "cannot create " + path + "/sdmc: " + std::strerror(errno);
        return false;
    }
    std::fprintf(stderr, "nxnow: data in %s/sdmc:\n", path.c_str());
    return true;
}

std::string_view BundledFile(const char* path)
{
    const romfs::Resource& resource = romfs::get(path);
    if (!resource.valid())
        return {};
    return {reinterpret_cast<const char*>(resource.data()), resource.size()};
}

// Buttons and a screen, no touchscreen: the TV layout (no touch controller,
// no notch settings).
bool IsTelevision()
{
    return true;
}

// No system keyboard: the purple keyboard types everywhere.
bool StartTextInput()
{
    return false;
}

void StopTextInput() {}

bool TextInputActive()
{
    return false;
}

bool ScreenKeyboardShown()
{
    return false;
}

ScreenInsets ReadScreenInsets()
{
    return {};
}

void FingerToInterface(float window_x, float window_y, float& x, float& y)
{
    const float scale = std::max(0.001f, brls::Application::windowScale);
    x = (window_x * static_cast<float>(brls::Application::windowWidth) - brls::Application::contentInsetLeft) / scale;
    y = (window_y * static_cast<float>(brls::Application::windowHeight) - brls::Application::contentInsetTop) / scale;
}

void SetAvoidNotch(bool)
{
    brls::Application::setContentInsets(0, 0, 0, 0);
}

void SetInterfaceSize(int percent)
{
    brls::Application::setInterfaceZoom(static_cast<float>(percent) / 100.0f);
}

void SetStreamWifiLock(bool) {}

// Wi-Fi (whatever its interface's name, "rename_wlan0" on the H700
// handhelds) with its signal from nl80211, else a cable or USB adapter.
NetworkConnectionInfo ReadNetworkConnection()
{
    NetworkConnectionInfo info;
    const linux_wifi::Link wifi = linux_wifi::ReadLink();
    if (!wifi.name.empty())
    {
        info.type = NetworkConnectionType::Wifi;
        info.signal_strength = wifi.signal_dbm != 0 ? linux_wifi::Bars(wifi.signal_dbm) : -1;
        return info;
    }
    if (linux_wifi::EthernetConnected())
    {
        info.type = NetworkConnectionType::Ethernet;
        return info;
    }
    info.connected = false;
    return info;
}

// No video chip a program can reach: H.264 in software.
bool DecodesInHardware(video::VideoCodec codec)
{
    return codec == video::VideoCodec::H264;
}

} // namespace nxnow::mobile

#endif
