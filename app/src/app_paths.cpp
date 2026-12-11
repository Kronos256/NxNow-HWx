#include "app_paths.hpp"
#include <sys/stat.h>

namespace nxnow
{
const std::string& AppHomePath()
{
    // On phones, and on Linux (where mobile::EnterDataDirectory enters the data
    // folder), this is a relative path inside the private data folder, with the
    // same layout as on the Switch.
    static const std::string path = "sdmc:/switch/NXNow";
    return path;
}

void PrepareAppStorage()
{
#ifdef __SWITCH__
    mkdir("sdmc:/switch", 0777);
    mkdir(AppHomePath().c_str(), 0777);
#elif defined(NXNOW_MOBILE)
    // The Switch build creates these where they are used, only on the console.
    mkdir("sdmc:/switch", 0700);
    mkdir(AppHomePath().c_str(), 0700);
    mkdir((AppHomePath() + "/nte").c_str(), 0700);
#endif
}
}