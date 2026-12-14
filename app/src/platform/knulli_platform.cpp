#if defined(PLATFORM_KNULLI)

// Knulli (Anbernic H700 handhelds): the functions mobile_platform.hpp
// declares, for a Linux handheld with buttons and no touchscreen.

#include "mobile_platform.hpp"

#include <borealis.hpp>
#include <romfs/romfs.hpp>

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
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

std::string ReadFirstLine(const char* path)
{
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    return line;
}
} // namespace

// NXNOW_HOME when the port's script gives one; otherwise ~/.config/nxnow
// (/userdata/system/.config/nxnow on Knulli), which updates keep.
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
    if (!MakeFolders(path))
    {
        error = "cannot create the data folder " + path + ": " + std::strerror(errno);
        return false;
    }
    if (chdir(path.c_str()) != 0)
    {
        error = "cannot enter the data folder " + path + ": " + std::strerror(errno);
        return false;
    }
    if (mkdir("sdmc:", 0700) != 0 && errno != EEXIST)
    {
        error = std::string("cannot create the data folder: ") + std::strerror(errno);
        return false;
    }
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

void SetStreamWifiLock(bool) {}

// Wi-Fi from /proc/net/wireless (its link quality, out of 70, in bars),
// otherwise a cable when an Ethernet port has a carrier.
NetworkConnectionInfo ReadNetworkConnection()
{
    NetworkConnectionInfo info;
    std::ifstream wireless("/proc/net/wireless");
    std::string line;
    for (int row = 0; std::getline(wireless, line); ++row)
    {
        if (row < 2)
            continue;
        std::istringstream fields(line);
        std::string name, status;
        double quality = -1;
        if (!(fields >> name >> status >> quality))
            continue;
        name.erase(std::remove(name.begin(), name.end(), ':'), name.end());
        if (ReadFirstLine(("/sys/class/net/" + name + "/operstate").c_str()) != "up")
            continue;
        info.type = NetworkConnectionType::Wifi;
        info.signal_strength = quality >= 50 ? 3 : quality >= 35 ? 2 : quality >= 20 ? 1 : 0;
        return info;
    }
    for (const char* port : {"eth0", "eth1", "usb0"})
    {
        if (ReadFirstLine((std::string("/sys/class/net/") + port + "/carrier").c_str()) == "1")
        {
            info.type = NetworkConnectionType::Ethernet;
            return info;
        }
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
