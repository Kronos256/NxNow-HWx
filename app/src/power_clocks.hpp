#pragma once

#include <string>
#include <utility>
#include <vector>

namespace nxnow
{
// The CPU and GPU frequencies the RK3566 offers, in MHz, highest first, so the
// Settings page can cap them. Empty on any other machine (the H700, a desktop):
// the rows only appear where a cap means something.
std::vector<int> AvailableCpuMhz();
std::vector<int> AvailableGpuMhz();

// A game that was killed leaves the clock capped; this puts back what a previous
// run saved, then forgets it. Call once, at start-up.
void RestoreLeftoverPowerClocks();

// Caps the CPU (cpufreq) and the GPU (Mali devfreq) clock for as long as it
// lives, and restores the system's own values when it goes — or, after a crash,
// at the next start-up. A value of 0 leaves that clock alone. Applies to the
// RK3566 only; elsewhere it does nothing.
//
// The values the system had are written to a small backup file before the cap is
// applied, so a game that is killed — and NxNow with it — leaves nothing behind:
// the next start-up (or the launcher) restores it. A reboot clears both the
// clamps and the backup, which lives in /tmp.
class PowerClocks
{
  public:
    PowerClocks(int cpu_mhz, int gpu_mhz);
    ~PowerClocks();
    PowerClocks(const PowerClocks&) = delete;
    PowerClocks& operator=(const PowerClocks&) = delete;

  private:
    std::vector<std::pair<std::string, std::string>> saved_;
};
} // namespace nxnow
