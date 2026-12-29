#!/usr/bin/env python3
"""Applies the macOS changes to a DXVK 3.1.1 checkout.

Each change is a (file, old, new) triple, applied only when old is present and new is not.
Running it twice changes nothing, and a DXVK version where the text moved fails instead of building unpatched.
"""
import sys, pathlib

CHANGES = [
    # The Vulkan loader is libvulkan.1.dylib, and dlopen searches no Homebrew folder for a bare name
    ("src/vulkan/vulkan_loader.cpp",
     "    static const std::array<const char*, 2> dllNames = {{\n"
     "#ifdef _WIN32\n"
     "      \"winevulkan.dll\",\n"
     "      \"vulkan-1.dll\",\n"
     "#else\n",
     "    static const char* const dllNames[] = {\n"
     "#ifdef _WIN32\n"
     "      \"winevulkan.dll\",\n"
     "      \"vulkan-1.dll\",\n"
     "#elif defined(__APPLE__)\n"
     "      \"libvulkan.1.dylib\",\n"
     "      \"/opt/homebrew/lib/libvulkan.1.dylib\",\n"
     "      \"/usr/local/lib/libvulkan.1.dylib\",\n"
     "#else\n"),
    ("src/vulkan/vulkan_loader.cpp",
     "      \"libvulkan.so.1\",\n#endif\n    }};\n",
     "      \"libvulkan.so.1\",\n#endif\n    };\n"),
    # getExePath has a branch for Windows, Linux and FreeBSD only, and returns nothing elsewhere
    ("src/util/util_env.cpp",
     "#elif defined(__FreeBSD__)\n#include <sys/sysctl.h>\n#include <unistd.h>\n#include <limits.h>\n#endif\n",
     "#elif defined(__FreeBSD__)\n#include <sys/sysctl.h>\n#include <unistd.h>\n#include <limits.h>\n"
     "#elif defined(__APPLE__)\n#include <mach-o/dyld.h>\n#include <limits.h>\n#endif\n"),
    ("src/util/util_env.cpp",
     "#elif defined(__FreeBSD__)\n    int mib[4]",
     "#elif defined(__APPLE__)\n"
     "    std::array<char, PATH_MAX> exePath = {};\n"
     "    uint32_t size = exePath.size();\n"
     "    if (_NSGetExecutablePath(exePath.data(), &size) != 0)\n"
     "      return \"\";\n"
     "    return std::string(exePath.data());\n"
     "#elif defined(__FreeBSD__)\n    int mib[4]"),
    # macOS's pthread_setname_np names the calling thread only, and takes no thread argument
    ("src/util/util_env.cpp",
     "    ::pthread_setname_np(pthread_self(), posixName.data());\n",
     "#ifdef __APPLE__\n"
     "    ::pthread_setname_np(posixName.data());\n"
     "#else\n"
     "    ::pthread_setname_np(pthread_self(), posixName.data());\n"
     "#endif\n"),
    # The two features KosmicKrisp lacks.
    # D3D9 needs a geometry shader only for ProcessVertices, which the engine never calls,
    # and a fill mode that is not solid only for wireframe and point fill, which the next change draws solid.
    ("src/dxvk/dxvk_device_info.cpp",
     "      ENABLE_FEATURE(core.features, fillModeNonSolid, true),\n",
     "#ifdef __APPLE__\n"
     "      ENABLE_FEATURE(core.features, fillModeNonSolid, false),\n"
     "#else\n"
     "      ENABLE_FEATURE(core.features, fillModeNonSolid, true),\n"
     "#endif\n"),
    ("src/dxvk/dxvk_device_info.cpp",
     "      ENABLE_FEATURE(core.features, geometryShader, true),\n",
     "#ifdef __APPLE__\n"
     "      ENABLE_FEATURE(core.features, geometryShader, false),\n"
     "#else\n"
     "      ENABLE_FEATURE(core.features, geometryShader, true),\n"
     "#endif\n"),
    # Without fillModeNonSolid a pipeline must see only solid fill, so wireframe and point fill draw solid.
    # The engine sets them for debugging only.
    ("src/d3d9/d3d9_device.cpp",
     "    state.setPolygonMode(DecodeFillMode(D3DFILLMODE(rs[D3DRS_FILLMODE])));\n",
     "    VkPolygonMode polygonMode = DecodeFillMode(D3DFILLMODE(rs[D3DRS_FILLMODE]));\n"
     "    if (!m_dxvkDevice->features().core.features.fillModeNonSolid)\n"
     "      polygonMode = VK_POLYGON_MODE_FILL;\n"
     "    state.setPolygonMode(polygonMode);\n"),
    # SDL2 by its Homebrew paths when the bare name is not found
    ("src/wsi/sdl2/wsi_platform_sdl2.cpp",
     "      );\n    if (libsdl == nullptr)\n      throw DxvkError(\"SDL2 WSI: Failed to load SDL2 DLL.\");\n",
     "      );\n"
     "#if defined(__APPLE__)\n"
     "    if (libsdl == nullptr)\n"
     "      libsdl = LoadLibraryA(\"/opt/homebrew/lib/libSDL2-2.0.0.dylib\");\n"
     "    if (libsdl == nullptr)\n"
     "      libsdl = LoadLibraryA(\"/usr/local/lib/libSDL2-2.0.0.dylib\");\n"
     "#endif\n"
     "    if (libsdl == nullptr)\n      throw DxvkError(\"SDL2 WSI: Failed to load SDL2 DLL.\");\n"),
    # LoadLibraryA, GetProcAddress and the rest of the dlopen wrappers are under __unix__,
    # which Apple's clang does not define.
    ("src/util/util_win32_compat.h",
     "#if defined(__unix__)\n",
     "#if defined(__unix__) || defined(__APPLE__)\n"),
    # libc++'s <cmath> does not declare ::size_t, and d3d9_options.cpp includes this header first
    ("src/util/util_math.h",
     "#pragma once\n\n#include <cmath>\n",
     "#pragma once\n\n#include <cmath>\n#include <cstddef>\n"),
    # Apple's ld has no --version-script.
    # Without it the library exports its symbols of default visibility, Direct3DCreate9 among them.
    ("src/d3d9/meson.build",
     "if platform != 'windows'\n  d3d9_ld_args      += [ '-Wl,--version-script'",
     "if platform != 'windows' and platform != 'darwin'\n  d3d9_ld_args      += [ '-Wl,--version-script'"),
    # The pipeline cache kept on disk, so a pipeline is compiled once and not once per session.
    # NEW_FILES adds the class, and these hand its cache to each pipeline DXVK creates on a Mac.
    ("src/dxvk/meson.build",
     "  'dxvk_pipelayout.cpp',\n",
     "  'dxvk_pipelayout.cpp',\n  'dxvk_pipeline_cache_file.cpp',\n"),
    ("src/dxvk/dxvk_device.h",
     "#include \"dxvk_pipemanager.h\"\n",
     "#include \"dxvk_pipeline_cache_file.h\"\n#include \"dxvk_pipemanager.h\"\n"),
    ("src/dxvk/dxvk_device.h",
     "    DxvkObjects                 m_objects;\n",
     "    DxvkPipelineCacheFile       m_pipelineCache;\n    DxvkObjects                 m_objects;\n"),
    ("src/dxvk/dxvk_device.h",
     "    void waitForIdle();\n    \n  private:\n",
     "    void waitForIdle();\n\n"
     "    // The pipeline cache kept on disk between sessions\n"
     "    DxvkPipelineCacheFile& pipelineCache() {\n"
     "      return m_pipelineCache;\n"
     "    }\n    \n  private:\n"),
    ("src/dxvk/dxvk_device.cpp",
     "    m_objects           (this),\n",
     "    m_pipelineCache     (vkd),\n    m_objects           (this),\n"),
    ("src/dxvk/dxvk_device.cpp",
     "vkCreateComputePipelines(m_vkd->device(),\n      VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);\n",
     "vkCreateComputePipelines(m_vkd->device(),\n      m_pipelineCache.handle(), 1, &pipelineInfo, nullptr, &pipeline);\n"
     "    m_pipelineCache.notifyPipelineCreated();\n"),
    ("src/dxvk/dxvk_device.cpp",
     "vkCreateGraphicsPipelines(m_vkd->device(),\n      VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);\n",
     "vkCreateGraphicsPipelines(m_vkd->device(),\n      m_pipelineCache.handle(), 1, &pipelineInfo, nullptr, &pipeline);\n"
     "    m_pipelineCache.notifyPipelineCreated();\n"),
    ("src/dxvk/dxvk_compute.cpp",
     "vkCreateComputePipelines(vk->device(),\n          VK_NULL_HANDLE, 1, &info, nullptr, &pipeline);\n",
     "vkCreateComputePipelines(vk->device(),\n          m_device->pipelineCache().handle(), 1, &info, nullptr, &pipeline);\n"
     "    m_device->pipelineCache().notifyPipelineCreated();\n"),
    ("src/dxvk/dxvk_graphics.cpp",
     "vkCreateGraphicsPipelines(vk->device(), VK_NULL_HANDLE, 1, &info, nullptr, &pipeline);\n\n    if (vr != VK_SUCCESS) {\n",
     "vkCreateGraphicsPipelines(vk->device(),\n      m_device->pipelineCache().handle(), 1, &info, nullptr, &pipeline);\n"
     "    m_device->pipelineCache().notifyPipelineCreated();\n\n    if (vr != VK_SUCCESS) {\n"),
]

# Files of our own, kept beside this script and copied into the checkout
NEW_FILES = ["src/dxvk/dxvk_pipeline_cache_file.h", "src/dxvk/dxvk_pipeline_cache_file.cpp"]


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: mac.patch.py <dxvk checkout>")
    root = pathlib.Path(sys.argv[1])
    applied = already = 0
    for rel, old, new in CHANGES:
        p = root / rel
        with open(p, encoding='utf-8', newline='') as f:
            text = f.read()
        if new in text:
            already += 1
            continue
        if text.count(old) != 1:
            sys.exit("mac.patch.py: %s: the text to change is %s" %
                     (rel, "missing" if old not in text else "not unique"))
        text = text.replace(old, new, 1)
        with open(p, 'w', encoding='utf-8', newline='') as f:
            f.write(text)
        applied += 1
    for rel in NEW_FILES:
        p = root / rel
        data = (pathlib.Path(__file__).parent / p.name).read_bytes()
        if not p.exists() or p.read_bytes() != data:
            p.write_bytes(data)
    print("mac.patch.py: %d applied, %d already present, of %d" % (applied, already, len(CHANGES)))


if __name__ == '__main__':
    main()
