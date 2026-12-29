#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <utility>

#include <dlfcn.h>
#include <limits.h>
#include <mach-o/loader.h>
#include <unistd.h>

#include "dxvk_pipeline_cache_file.h"

#include "../util/log/log.h"
#include "../util/util_bit.h"
#include "../util/util_env.h"
#include "../util/util_string.h"

namespace dxvk {

  static constexpr std::array<char, 8u> CacheMagic = {{ 'D', 'X', 'V', 'K', 'P', 'C', '0', '1' }};


  DxvkPipelineCacheFile::DxvkPipelineCacheFile(const Rc<vk::DeviceFn>& vkd)
  : m_vkd(vkd) {
    if (env::getEnvVar("DXVK_PIPELINE_CACHE") == "0")
      return;

    if (!findDriver() || !findPath()) {
      Logger::warn("Pipeline cache: no driver id or no folder to keep it in, disabled");
      return;
    }

    std::vector<char> data = load();

    VkPipelineCacheCreateInfo info = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
    info.initialDataSize = data.size();
    info.pInitialData    = data.data();

    if (m_vkd->vkCreatePipelineCache(m_vkd->device(), &info, nullptr, &m_cache)) {
      m_cache = VK_NULL_HANDLE;
      Logger::warn("Pipeline cache: could not be created, disabled");
      return;
    }

    m_savedSize = data.size();
    Logger::info(str::format("Pipeline cache: ", m_path, ", ", data.size() >> 10u, " KB loaded"));

    m_thread = dxvk::thread([this] { runWriter(); });
  }


  DxvkPipelineCacheFile::~DxvkPipelineCacheFile() {
    if (!m_cache)
      return;

    { std::lock_guard lock(m_mutex);
      m_stop = true;
    }

    m_cond.notify_one();
    m_thread.join();

    m_vkd->vkDestroyPipelineCache(m_vkd->device(), m_cache, nullptr);
  }


  void DxvkPipelineCacheFile::notifyPipelineCreated() {
    if (!m_cache)
      return;

    { std::lock_guard lock(m_mutex);
      m_dirty = true;
    }

    m_cond.notify_one();
  }


  bool DxvkPipelineCacheFile::findDriver() {
    // A device function's address lies in the driver, and its library's header holds the build id
    Dl_info lib = { };

    if (!::dladdr(reinterpret_cast<const void*>(m_vkd->vkCreateGraphicsPipelines), &lib) || !lib.dli_fbase)
      return false;

    auto header = reinterpret_cast<const mach_header_64*>(lib.dli_fbase);

    if (header->magic != MH_MAGIC_64)
      return false;

    auto command = reinterpret_cast<const char*>(header + 1);

    for (uint32_t i = 0; i < header->ncmds; i++) {
      auto info = reinterpret_cast<const load_command*>(command);

      if (info->cmd == LC_UUID) {
        std::memcpy(m_driver.data(), reinterpret_cast<const uuid_command*>(command)->uuid, m_driver.size());
        return true;
      }

      command += info->cmdsize;
    }

    return false;
  }


  bool DxvkPipelineCacheFile::findPath() {
    std::string folder = env::getEnvVar("DXVK_SHADER_CACHE_PATH");

    if (folder.empty()) {
      folder = env::getEnvVar("XDG_CACHE_HOME");

      if (folder.empty()) {
        folder = env::getEnvVar("HOME");

        if (folder.empty())
          return false;

        folder += "/.cache";
        env::createDirectory(folder);
      }

      folder += "/dxvk";
    }

    env::createDirectory(folder);

    // The engine runs every game from the game's own folder, so each game gets its own file.
    // The program's path is left out: macOS runs a downloaded app from a new place each time until it is moved
    std::array<char, PATH_MAX> game = { };

    if (!::getcwd(game.data(), game.size()))
      return false;

    uint64_t hash = bit::fnv1a_init();

    for (const char* c = game.data(); *c; c++)
      hash = bit::fnv1a_iter(hash, uint8_t(*c));

    m_path = str::format(folder, "/", std::hex, std::setw(16u), std::setfill('0'), hash, ".pipelines.bin");
    return true;
  }


  std::vector<char> DxvkPipelineCacheFile::load() const {
    std::vector<char> data;
    std::FILE* file = std::fopen(m_path.c_str(), "rb");

    if (!file)
      return data;

    Header header = { };

    bool valid = std::fread(&header, sizeof(header), 1u, file) == 1u
              && header.magic == CacheMagic
              && header.driver == m_driver
              && header.size <= MaxSize;

    if (valid) {
      data.resize(header.size);

      valid = std::fread(data.data(), 1u, data.size(), file) == data.size()
           && computeChecksum(data.data(), data.size()) == header.checksum;
    }

    std::fclose(file);

    if (!valid) {
      Logger::info("Pipeline cache: the file is damaged or another driver's, starting over");
      data.clear();
    }

    return data;
  }


  void DxvkPipelineCacheFile::save() {
    size_t size = 0u;

    if (m_vkd->vkGetPipelineCacheData(m_vkd->device(), m_cache, &size, nullptr)
     || size == m_savedSize || size > MaxSize)
      return;

    std::vector<char> data(size);

    // VK_INCOMPLETE means another thread added a pipeline in between, and that one asks for a save of its own
    if (m_vkd->vkGetPipelineCacheData(m_vkd->device(), m_cache, &size, data.data()) < 0)
      return;

    Header header = { };
    header.magic    = CacheMagic;
    header.driver   = m_driver;
    header.size     = size;
    header.checksum = computeChecksum(data.data(), size);

    // Written beside the old file and then renamed over it, so a crash never leaves half a file
    std::string temp = str::format(m_path, ".", ::getpid());
    std::FILE* file = std::fopen(temp.c_str(), "wb");

    if (!file)
      return;

    bool written = std::fwrite(&header, sizeof(header), 1u, file) == 1u
                && std::fwrite(data.data(), 1u, size, file) == size;

    written = !std::fclose(file) && written;

    if (written && !std::rename(temp.c_str(), m_path.c_str()))
      m_savedSize = size;
    else
      std::remove(temp.c_str());
  }


  void DxvkPipelineCacheFile::runWriter() {
    env::setThreadName("dxvk-pipecache");

    std::unique_lock lock(m_mutex);

    while (true) {
      m_cond.wait(lock, [this] { return m_dirty || m_stop; });

      // New pipelines come in bursts, so wait for the rest of one
      if (!m_stop)
        m_cond.wait_for(lock, std::chrono::seconds(3), [this] { return m_stop; });

      if (std::exchange(m_dirty, false)) {
        lock.unlock();
        save();
        lock.lock();
      }

      if (m_stop && !m_dirty)
        return;
    }
  }


  uint64_t DxvkPipelineCacheFile::computeChecksum(const char* data, size_t size) {
    uint64_t hash = 0xcbf29ce484222325ull;

    for (size_t i = 0; i < size; i += sizeof(uint64_t)) {
      uint64_t word = 0u;
      std::memcpy(&word, data + i, std::min(sizeof(word), size - i));
      hash = (hash ^ word) * 0x100000001b3ull;
      hash ^= hash >> 32u;
    }

    return hash;
  }

}
