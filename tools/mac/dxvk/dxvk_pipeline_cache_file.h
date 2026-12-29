#pragma once

#include <array>
#include <string>
#include <vector>

#include "../util/thread.h"

#include "../vulkan/vulkan_loader.h"

namespace dxvk {

  // A Vulkan pipeline cache kept on disk between sessions.
  // The Mac's driver keeps none of its own, so without it every pipeline is compiled again in every session.
  // DXVK_PIPELINE_CACHE=0 turns it off
  class DxvkPipelineCacheFile {

  public:

    explicit DxvkPipelineCacheFile(const Rc<vk::DeviceFn>& vkd);

    ~DxvkPipelineCacheFile();

    DxvkPipelineCacheFile             (const DxvkPipelineCacheFile&) = delete;
    DxvkPipelineCacheFile& operator = (const DxvkPipelineCacheFile&) = delete;

    // The cache to create a pipeline with, or VK_NULL_HANDLE
    VkPipelineCache handle() const {
      return m_cache;
    }

    // Called after a pipeline was created with the cache, from any thread
    void notifyPipelineCreated();

  private:

    // The driver library's own build id, which changes with every build of it
    using DriverId = std::array<uint8_t, 16u>;

    struct Header {
      std::array<char, 8u> magic;
      DriverId             driver;
      uint64_t             size;
      uint64_t             checksum;
    };

    // Each pipeline takes about 300 KB, in memory too, so the file stops growing here
    static constexpr size_t MaxSize = size_t(128u) << 20u;

    Rc<vk::DeviceFn>          m_vkd;
    VkPipelineCache           m_cache = VK_NULL_HANDLE;
    DriverId                  m_driver = { };
    std::string               m_path;
    size_t                    m_savedSize = 0u;

    dxvk::mutex               m_mutex;
    dxvk::condition_variable  m_cond;
    bool                      m_dirty = false;
    bool                      m_stop = false;
    dxvk::thread              m_thread;

    bool findDriver();
    bool findPath();
    std::vector<char> load() const;
    void save();
    void runWriter();

    static uint64_t computeChecksum(const char* data, size_t size);

  };

}
