#ifndef LTLAUNCH_GPU_H
#define LTLAUNCH_GPU_H

#include <string>
#include <vector>

namespace ltlaunch {

// A graphics card the engine can run on
struct Gpu
{
    std::string m_sName;
    std::string m_sId; // Its PCI ids as Windows writes them, or its Vulkan UUID on Linux
    bool m_bPowerSaving = false; // The card Windows' Power saving setting picks
    bool m_bHighPerformance = false; // The card its High performance setting picks
};

// This PC's graphics cards, without software renderers. Empty when they can't be read.
std::vector<Gpu> ListGpus();

// The index of the card the player chose, or -1 for automatic.
// On Windows it's the engine's own entry in Windows' graphics settings, and on Linux gpu= in sIniPath.
int ChosenGpu(const std::vector<Gpu> &gpus, const std::string &sEnginePath, const std::string &sIniPath);

// Saves the choice, -1 for automatic. False when it can't be written.
bool ChooseGpu(const std::vector<Gpu> &gpus, int iGpu, const std::string &sEnginePath, const std::string &sIniPath);

// What DXVK_FILTER_DEVICE_UUID is set to for the game, empty for automatic and on Windows.
// A saved card that's gone counts as automatic, because DXVK would find no card at all.
std::string GpuFilter(const std::string &sIniPath);

// One program's entry in Windows' graphics settings, such as "GpuPreference=2;AutoHDREnable=1;".
// Its other settings are kept.
int GpuInEntry(const std::string &sEntry, const std::vector<Gpu> &gpus);
std::string EntryWithGpu(const std::string &sEntry, const Gpu *pGpu);

} // namespace ltlaunch

#endif
