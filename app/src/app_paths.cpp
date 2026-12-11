#include "app_paths.hpp"
#include <cstdlib>
#include <sys/stat.h>

namespace nxnow
{
const std::string& AppHomePath()
{
#if defined(NXNOW_LINUX)
    // KNULLI: an absolute data folder (the launcher sets NXNOW_DATA_DIR). The
    // current directory stays the port folder, so the resources/ tree and
    // Borealis's own "./resources/..." both load normally.
    static const std::string path = [] {
        const char* env = std::getenv("NXNOW_DATA_DIR");
        return std::string((env && *env) ? env : "/storage/roms/ports/NxNow-HWx/data");
    }();
    return path;
#else
    // On phones this is a relative path inside the app's private data folder
    // (see mobile::EnterDataDirectory), with the same layout as on the Switch.
    static const std::string path = "sdmc:/switch/NXNow";
    return path;
#endif
}

void PrepareAppStorage()
{
#ifdef __SWITCH__
    mkdir("sdmc:/switch", 0777);
    mkdir(AppHomePath().c_str(), 0777);
#elif defined(NXNOW_LINUX)
    mkdir(AppHomePath().c_str(), 0700);
    mkdir((AppHomePath() + "/nte").c_str(), 0700);
#elif defined(NXNOW_MOBILE)
    // The Switch build creates these where they are used, only on the console.
    mkdir("sdmc:/switch", 0700);
    mkdir(AppHomePath().c_str(), 0700);
    mkdir((AppHomePath() + "/nte").c_str(), 0700);
#endif
}
}
