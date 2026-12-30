#pragma once

#include <openxr/openxr.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace wuhu::vr {

// Per-platform graphics device behind the hello VR target.
// Windows uses D3D11; Android uses Vulkan.
class Graphics {
 public:
  virtual ~Graphics() = default;

  // Graphics binding passed in XrSessionCreateInfo::next.
  virtual const void* Binding() const = 0;

  // Picks a swapchain color format from the runtime's list.
  virtual int64_t SelectColorFormat(const std::vector<int64_t>& runtime_formats) = 0;

  // XrSwapchainUsageFlags used when creating swapchains.
  virtual int64_t SwapchainUsageFlags() const = 0;

  // Creates one platform image per swapchain image.
  virtual bool CreateSwapchainImages(XrSwapchain swapchain, uint32_t width, uint32_t height,
                                     std::string& error) = 0;

  // Clears the acquired image with a linear RGBA color.
  virtual bool ClearImage(XrSwapchain swapchain, uint32_t image_index, const float rgba[4],
                          std::string& error) = 0;
};

// Instance extensions required by the platform graphics binding.
std::vector<const char*> GraphicsInstanceExtensions();

// Creates the platform graphics device for an OpenXR system.
std::unique_ptr<Graphics> CreateGraphics(XrInstance instance, XrSystemId system_id,
                                         std::string& error);

// Writes one log line to stdout (Windows) or logcat (Android).
void LogLine(const char* line);

}  // namespace wuhu::vr
