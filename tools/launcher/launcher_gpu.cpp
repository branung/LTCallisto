#include "launcher_gpu.h"
#include "launcher_core.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <dxgi1_6.h>
#elif defined(LTLAUNCH_VULKAN)
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <cstdio>
#endif

namespace ltlaunch {

namespace {

// GpuPreference's values: Windows' Power saving and High performance, and the card SpecificAdapter names, which needs Windows 11
const char *kPowerSaving = "1";
const char *kHighPerformance = "2";
const char *kSpecific = "1073741824";

std::vector<ConfigValue> EntryFields(const std::string &sEntry)
{
    std::vector<ConfigValue> fields;
    size_t i = 0;
    while (i < sEntry.size())
    {
        size_t nEnd = sEntry.find(';', i);
        if (nEnd == std::string::npos) nEnd = sEntry.size();
        const std::string sField = sEntry.substr(i, nEnd - i);
        const size_t eq = sField.find('=');
        if (eq != std::string::npos) fields.push_back({ sField.substr(0, eq), sField.substr(eq + 1) });
        i = nEnd + 1;
    }
    return fields;
}

} // namespace

int GpuInEntry(const std::string &sEntry, const std::vector<Gpu> &gpus)
{
    std::string sPreference, sAdapter;
    for (const ConfigValue &field : EntryFields(sEntry))
    {
        if (field.m_sName == "GpuPreference") sPreference = field.m_sValue;
        else if (field.m_sName == "SpecificAdapter") sAdapter = field.m_sValue;
    }
    for (size_t i = 0; i < gpus.size(); ++i)
        if ((sPreference == kPowerSaving && gpus[i].m_bPowerSaving) ||
            (sPreference == kHighPerformance && gpus[i].m_bHighPerformance) ||
            (sPreference == kSpecific && gpus[i].m_sId == sAdapter))
            return (int)i;
    return -1;
}

std::string EntryWithGpu(const std::string &sEntry, const Gpu *pGpu)
{
    std::string s;
    for (const ConfigValue &field : EntryFields(sEntry))
        if (field.m_sName != "GpuPreference" && field.m_sName != "SpecificAdapter")
            s += field.m_sName + "=" + field.m_sValue + ";";
    if (!pGpu) return s;

    // The first two work on Windows 10 too
    if (pGpu->m_bHighPerformance) return s + "GpuPreference=" + kHighPerformance + ";";
    if (pGpu->m_bPowerSaving) return s + "GpuPreference=" + kPowerSaving + ";";
    return s + "SpecificAdapter=" + pGpu->m_sId + ";GpuPreference=" + kSpecific + ";";
}

#ifdef _WIN32

namespace {

const wchar_t *kEntriesKey = L"Software\\Microsoft\\DirectX\\UserGpuPreferences";

std::wstring Wide(const std::string &s)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
    std::wstring w((size_t)n, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

std::string Narrow(const wchar_t *pText)
{
    const int n = WideCharToMultiByte(CP_UTF8, 0, pText, -1, NULL, 0, NULL, NULL);
    if (n <= 1) return std::string();
    std::string s((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, pText, -1, &s[0], n, NULL, NULL);
    s.resize((size_t)n - 1);
    return s;
}

// Windows names a program's entry by its full path
std::wstring EntryName(const std::string &sEnginePath)
{
    const std::wstring sPath = Wide(sEnginePath);
    const DWORD n = GetFullPathNameW(sPath.c_str(), 0, NULL, NULL);
    if (n == 0) return sPath;
    std::wstring sFull(n, L'\0');
    sFull.resize(GetFullPathNameW(sPath.c_str(), n, &sFull[0], NULL));
    return sFull;
}

std::string ReadEntry(const std::wstring &sName)
{
    DWORD nBytes = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, kEntriesKey, sName.c_str(), RRF_RT_REG_SZ, NULL, NULL, &nBytes) != ERROR_SUCCESS)
        return std::string();
    std::vector<wchar_t> text(nBytes / sizeof(wchar_t) + 1);
    if (RegGetValueW(HKEY_CURRENT_USER, kEntriesKey, sName.c_str(), RRF_RT_REG_SZ, NULL, &text[0], &nBytes) != ERROR_SUCCESS)
        return std::string();
    return Narrow(&text[0]);
}

bool WriteEntry(const std::wstring &sName, const std::string &sEntry)
{
    if (sEntry.empty())
    {
        const LSTATUS nResult = RegDeleteKeyValueW(HKEY_CURRENT_USER, kEntriesKey, sName.c_str());
        return nResult == ERROR_SUCCESS || nResult == ERROR_FILE_NOT_FOUND;
    }
    const std::wstring sText = Wide(sEntry);
    return RegSetKeyValueW(HKEY_CURRENT_USER, kEntriesKey, sName.c_str(), REG_SZ, sText.c_str(),
                           (DWORD)((sText.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}

std::string AdapterId(const DXGI_ADAPTER_DESC1 &desc)
{
    char buf[40];
    wsprintfA(buf, "%X&%X&%X", desc.VendorId, desc.DeviceId, desc.SubSysId);
    return buf;
}

} // namespace

std::vector<Gpu> ListGpus()
{
    std::vector<Gpu> gpus;
    IDXGIFactory6 *pFactory = NULL; // Windows 10 1803, which is also the first with a setting for each program
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&pFactory)))) return gpus;

    std::vector<SIZE_T> memory;
    const DXGI_GPU_PREFERENCE orders[] = { DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, DXGI_GPU_PREFERENCE_MINIMUM_POWER };
    size_t first[2] = { 0, 0 };
    for (int o = 0; o < 2; ++o)
    {
        bool bFirst = true;
        IDXGIAdapter1 *pAdapter = NULL;
        for (UINT i = 0; SUCCEEDED(pFactory->EnumAdapterByGpuPreference(i, orders[o], IID_PPV_ARGS(&pAdapter))); ++i)
        {
            DXGI_ADAPTER_DESC1 desc;
            const bool bRead = SUCCEEDED(pAdapter->GetDesc1(&desc));
            pAdapter->Release();
            if (!bRead || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;

            // Two cards with the same ids can't be told apart in the setting, so they share a row
            const std::string sId = AdapterId(desc);
            size_t n = 0;
            while (n < gpus.size() && gpus[n].m_sId != sId) ++n;
            if (n == gpus.size())
            {
                Gpu gpu;
                gpu.m_sName = Narrow(desc.Description);
                gpu.m_sId = sId;
                gpus.push_back(gpu);
                memory.push_back(desc.DedicatedVideoMemory);
            }
            if (bFirst) first[o] = n;
            bFirst = false;
        }
    }
    pFactory->Release();
    if (gpus.empty()) return gpus;

    // A setting for the launcher itself puts the same card first in both orders.
    // An integrated card has little memory of its own, so that tells them apart instead.
    if (first[0] == first[1])
        for (size_t i = 0; i < gpus.size(); ++i)
        {
            if (memory[i] > memory[first[0]]) first[0] = i;
            if (memory[i] < memory[first[1]]) first[1] = i;
        }
    gpus[first[0]].m_bHighPerformance = true;
    gpus[first[1]].m_bPowerSaving = true;
    return gpus;
}

int ChosenGpu(const std::vector<Gpu> &gpus, const std::string &sEnginePath, const std::string &)
{
    return GpuInEntry(ReadEntry(EntryName(sEnginePath)), gpus);
}

bool ChooseGpu(const std::vector<Gpu> &gpus, int iGpu, const std::string &sEnginePath, const std::string &)
{
    const std::wstring sName = EntryName(sEnginePath);
    return WriteEntry(sName, EntryWithGpu(ReadEntry(sName), iGpu >= 0 ? &gpus[(size_t)iGpu] : NULL));
}

std::string GpuFilter(const std::string &)
{
    return std::string();
}

#else

#ifdef LTLAUNCH_VULKAN
// Asks Vulkan, which DXVK draws with. The library is loaded here, so the launcher starts without it.
std::vector<Gpu> ListGpus()
{
    std::vector<Gpu> gpus;
    void *pLib = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!pLib) return gpus;
    const PFN_vkGetInstanceProcAddr pGet = (PFN_vkGetInstanceProcAddr)dlsym(pLib, "vkGetInstanceProcAddr");
    const PFN_vkCreateInstance pCreate = pGet ? (PFN_vkCreateInstance)pGet(VK_NULL_HANDLE, "vkCreateInstance") : 0;

    VkApplicationInfo app = {};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (pCreate && pCreate(&info, 0, &instance) == VK_SUCCESS)
    {
        const PFN_vkEnumeratePhysicalDevices pEnum =
            (PFN_vkEnumeratePhysicalDevices)pGet(instance, "vkEnumeratePhysicalDevices");
        const PFN_vkGetPhysicalDeviceProperties pProps1 =
            (PFN_vkGetPhysicalDeviceProperties)pGet(instance, "vkGetPhysicalDeviceProperties");
        const PFN_vkGetPhysicalDeviceProperties2 pProps2 =
            (PFN_vkGetPhysicalDeviceProperties2)pGet(instance, "vkGetPhysicalDeviceProperties2");
        const PFN_vkDestroyInstance pDestroy = (PFN_vkDestroyInstance)pGet(instance, "vkDestroyInstance");

        uint32_t nDevices = 0;
        std::vector<VkPhysicalDevice> devices;
        if (pEnum && pProps1 && pProps2 && pEnum(instance, &nDevices, 0) == VK_SUCCESS && nDevices > 0)
        {
            devices.resize(nDevices);
            if (pEnum(instance, &nDevices, &devices[0]) < 0) nDevices = 0;
            devices.resize(nDevices);
        }
        for (VkPhysicalDevice device : devices)
        {
            VkPhysicalDeviceProperties old = {};
            pProps1(device, &old);
            if (old.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU || old.apiVersion < VK_API_VERSION_1_3) continue; // DXVK needs 1.3

            VkPhysicalDeviceIDProperties id = {};
            id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
            VkPhysicalDeviceProperties2 props = {};
            props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
            props.pNext = &id;
            pProps2(device, &props);

            Gpu gpu;
            gpu.m_sName = props.properties.deviceName;
            for (uint8_t b : id.deviceUUID)
            {
                char buf[3];
                snprintf(buf, sizeof(buf), "%02x", b);
                gpu.m_sId += buf;
            }
            gpus.push_back(gpu);
        }
        if (pDestroy) pDestroy(instance, 0);
    }
    dlclose(pLib);
    return gpus;
}
#else
std::vector<Gpu> ListGpus()
{
    return {};
}
#endif

int ChosenGpu(const std::vector<Gpu> &gpus, const std::string &, const std::string &sIniPath)
{
    const std::string sId = GetIniValue(sIniPath, "gpu");
    for (size_t i = 0; i < gpus.size(); ++i)
        if (!sId.empty() && gpus[i].m_sId == sId) return (int)i;
    return -1;
}

bool ChooseGpu(const std::vector<Gpu> &gpus, int iGpu, const std::string &, const std::string &sIniPath)
{
    return SetIniValue(sIniPath, "gpu", iGpu >= 0 ? gpus[(size_t)iGpu].m_sId : std::string());
}

std::string GpuFilter(const std::string &sIniPath)
{
    if (GetIniValue(sIniPath, "gpu").empty()) return std::string();
    const std::vector<Gpu> gpus = ListGpus();
    const int iGpu = ChosenGpu(gpus, std::string(), sIniPath);
    return iGpu >= 0 ? gpus[(size_t)iGpu].m_sId : std::string();
}

#endif

} // namespace ltlaunch
