#include "platform.h"

#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/window.h>
#include <jni.h>
#include <vulkan/vulkan.h>

#include <openxr/openxr_platform.h>

#include <cstdio>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace wuhu::vr {
namespace {

std::string VkText(VkResult result) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "VkResult %d", static_cast<int>(result));
  return buffer;
}

template <typename T>
bool LoadXrFunction(XrInstance instance, const char* name, T& out) {
  PFN_xrVoidFunction fn = nullptr;
  if (XR_FAILED(xrGetInstanceProcAddr(instance, name, &fn)) || fn == nullptr) {
    return false;
  }
  out = reinterpret_cast<T>(fn);
  return true;
}

std::vector<std::string> SplitSpaceSeparated(const std::string& text) {
  std::vector<std::string> parts;
  size_t pos = 0;
  while (pos < text.size()) {
    while (pos < text.size() && text[pos] == ' ') {
      ++pos;
    }
    size_t end = text.find(' ', pos);
    if (end == std::string::npos) {
      end = text.size();
    }
    if (end > pos) {
      parts.push_back(text.substr(pos, end - pos));
    }
    pos = end;
  }
  return parts;
}

template <typename GetFn>
XrResult GetExtensionText(GetFn fn, XrInstance instance, XrSystemId system_id,
                          std::string& out) {
  uint32_t count = 0;
  XrResult r = fn(instance, system_id, 0, &count, nullptr);
  if (XR_FAILED(r)) {
    return r;
  }
  out.assign(count, '\0');
  r = fn(instance, system_id, count, &count, out.data());
  if (XR_SUCCEEDED(r) && !out.empty() && out.back() == '\0') {
    out.pop_back();
  }
  return r;
}

struct DeviceFns {
  PFN_vkGetImageMemoryRequirements GetImageMemoryRequirements = nullptr;
  PFN_vkAllocateMemory AllocateMemory = nullptr;
  PFN_vkFreeMemory FreeMemory = nullptr;
  PFN_vkBindImageMemory BindImageMemory = nullptr;
  PFN_vkCreateImageView CreateImageView = nullptr;
  PFN_vkDestroyImageView DestroyImageView = nullptr;
  PFN_vkCreateRenderPass CreateRenderPass = nullptr;
  PFN_vkDestroyRenderPass DestroyRenderPass = nullptr;
  PFN_vkCreateFramebuffer CreateFramebuffer = nullptr;
  PFN_vkDestroyFramebuffer DestroyFramebuffer = nullptr;
  PFN_vkCreateCommandPool CreateCommandPool = nullptr;
  PFN_vkDestroyCommandPool DestroyCommandPool = nullptr;
  PFN_vkAllocateCommandBuffers AllocateCommandBuffers = nullptr;
  PFN_vkResetCommandBuffer ResetCommandBuffer = nullptr;
  PFN_vkBeginCommandBuffer BeginCommandBuffer = nullptr;
  PFN_vkEndCommandBuffer EndCommandBuffer = nullptr;
  PFN_vkCmdBeginRenderPass CmdBeginRenderPass = nullptr;
  PFN_vkCmdEndRenderPass CmdEndRenderPass = nullptr;
  PFN_vkQueueSubmit QueueSubmit = nullptr;
  PFN_vkQueueWaitIdle QueueWaitIdle = nullptr;
  PFN_vkDeviceWaitIdle DeviceWaitIdle = nullptr;
  PFN_vkDestroyDevice DestroyDevice = nullptr;
};

class VulkanGraphics final : public Graphics {
 public:
  ~VulkanGraphics() override { Shutdown(); }

  bool Init(XrInstance xr_instance, XrSystemId system_id, std::string& error);
  const void* Binding() const override { return &binding_; }
  int64_t SelectColorFormat(const std::vector<int64_t>& runtime_formats) override;
  int64_t SwapchainUsageFlags() const override {
    return XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
  }
  bool CreateSwapchainImages(XrSwapchain swapchain, uint32_t width, uint32_t height,
                             std::string& error) override;
  bool ClearImage(XrSwapchain swapchain, uint32_t image_index, const float rgba[4],
                  std::string& error) override;

 private:
  bool LoadDeviceFunctions(std::string& error);
  uint32_t FindMemoryType(uint32_t type_bits, VkMemoryPropertyFlags properties) const;
  void Shutdown();

  struct Target {
    XrSwapchain swapchain = XR_NULL_HANDLE;
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<VkImage> images;
    std::vector<VkDeviceMemory> memories;
    std::vector<VkImageView> views;
    std::vector<VkFramebuffer> framebuffers;
  };

  XrInstance xr_instance_ = XR_NULL_HANDLE;
  XrSystemId system_id_ = XR_NULL_SYSTEM_ID;
  VkInstance vk_instance_ = VK_NULL_HANDLE;
  VkPhysicalDevice vk_physical_device_ = VK_NULL_HANDLE;
  VkDevice vk_device_ = VK_NULL_HANDLE;
  VkQueue queue_ = VK_NULL_HANDLE;
  uint32_t queue_family_ = 0;
  VkCommandPool command_pool_ = VK_NULL_HANDLE;
  VkCommandBuffer command_buffer_ = VK_NULL_HANDLE;
  VkRenderPass render_pass_ = VK_NULL_HANDLE;
  int64_t color_format_ = 0;
  XrGraphicsBindingVulkanKHR binding_{XR_TYPE_GRAPHICS_BINDING_VULKAN_KHR};
  DeviceFns fp_;
  std::vector<Target> targets_;
};

bool VulkanGraphics::Init(XrInstance xr_instance, XrSystemId system_id, std::string& error) {
  xr_instance_ = xr_instance;
  system_id_ = system_id;

  PFN_xrGetVulkanGraphicsRequirementsKHR get_requirements = nullptr;
  PFN_xrGetVulkanInstanceExtensionsKHR get_instance_ext = nullptr;
  PFN_xrGetVulkanDeviceExtensionsKHR get_device_ext = nullptr;
  PFN_xrGetVulkanGraphicsDeviceKHR get_device = nullptr;
  if (!LoadXrFunction(xr_instance, "xrGetVulkanGraphicsRequirementsKHR", get_requirements) ||
      !LoadXrFunction(xr_instance, "xrGetVulkanInstanceExtensionsKHR", get_instance_ext) ||
      !LoadXrFunction(xr_instance, "xrGetVulkanDeviceExtensionsKHR", get_device_ext) ||
      !LoadXrFunction(xr_instance, "xrGetVulkanGraphicsDeviceKHR", get_device)) {
    error = "XR_KHR_vulkan_enable functions are not available";
    return false;
  }

  XrGraphicsRequirementsVulkanKHR requirements{XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN_KHR};
  XrResult r = get_requirements(xr_instance, system_id, &requirements);
  if (XR_FAILED(r)) {
    error = "xrGetVulkanGraphicsRequirementsKHR failed";
    return false;
  }

  std::string instance_ext_text;
  r = GetExtensionText(get_instance_ext, xr_instance, system_id, instance_ext_text);
  if (XR_FAILED(r)) {
    error = "xrGetVulkanInstanceExtensionsKHR failed";
    return false;
  }
  std::vector<std::string> instance_ext_storage = SplitSpaceSeparated(instance_ext_text);
  std::vector<const char*> instance_exts;
  for (auto& name : instance_ext_storage) {
    instance_exts.push_back(name.c_str());
  }

  VkApplicationInfo app_info{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app_info.pApplicationName = "Wuhu Hello VR";
  app_info.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
  app_info.pEngineName = "WuhuSportsVR";
  app_info.engineVersion = VK_MAKE_VERSION(0, 1, 0);
  app_info.apiVersion = requirements.minApiVersionSupported > VK_API_VERSION_1_1
                            ? requirements.minApiVersionSupported
                            : VK_API_VERSION_1_1;

  VkInstanceCreateInfo instance_info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  instance_info.pApplicationInfo = &app_info;
  instance_info.enabledExtensionCount = static_cast<uint32_t>(instance_exts.size());
  instance_info.ppEnabledExtensionNames = instance_exts.empty() ? nullptr : instance_exts.data();
  VkResult vk = vkCreateInstance(&instance_info, nullptr, &vk_instance_);
  if (vk != VK_SUCCESS) {
    error = "vkCreateInstance failed: " + VkText(vk);
    return false;
  }

  uint32_t device_count = 0;
  vk = vkEnumeratePhysicalDevices(vk_instance_, &device_count, nullptr);
  if (vk != VK_SUCCESS || device_count == 0) {
    error = "no Vulkan physical device";
    return false;
  }
  r = get_device(xr_instance, system_id, vk_instance_, &vk_physical_device_);
  if (XR_FAILED(r)) {
    error = "xrGetVulkanGraphicsDeviceKHR failed";
    return false;
  }

  std::string device_ext_text;
  r = GetExtensionText(get_device_ext, xr_instance, system_id, device_ext_text);
  if (XR_FAILED(r)) {
    error = "xrGetVulkanDeviceExtensionsKHR failed";
    return false;
  }
  std::vector<std::string> device_ext_storage = SplitSpaceSeparated(device_ext_text);
  std::vector<const char*> device_exts;
  for (auto& name : device_ext_storage) {
    device_exts.push_back(name.c_str());
  }

  uint32_t family_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device_, &family_count, nullptr);
  std::vector<VkQueueFamilyProperties> families(family_count);
  vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device_, &family_count, families.data());
  bool found_family = false;
  for (uint32_t i = 0; i < family_count; ++i) {
    if (families[i].queueCount > 0 && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0) {
      queue_family_ = i;
      found_family = true;
      break;
    }
  }
  if (!found_family) {
    error = "no Vulkan graphics queue family";
    return false;
  }

  const float priority = 1.0f;
  VkDeviceQueueCreateInfo queue_info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  queue_info.queueFamilyIndex = queue_family_;
  queue_info.queueCount = 1;
  queue_info.pQueuePriorities = &priority;
  VkDeviceCreateInfo device_info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  device_info.queueCreateInfoCount = 1;
  device_info.pQueueCreateInfos = &queue_info;
  device_info.enabledExtensionCount = static_cast<uint32_t>(device_exts.size());
  device_info.ppEnabledExtensionNames = device_exts.empty() ? nullptr : device_exts.data();
  vk = vkCreateDevice(vk_physical_device_, &device_info, nullptr, &vk_device_);
  if (vk != VK_SUCCESS) {
    error = "vkCreateDevice failed: " + VkText(vk);
    return false;
  }
  vkGetDeviceQueue(vk_device_, queue_family_, 0, &queue_);

  if (!LoadDeviceFunctions(error)) {
    return false;
  }

  VkCommandPoolCreateInfo pool_info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  pool_info.queueFamilyIndex = queue_family_;
  vk = fp_.CreateCommandPool(vk_device_, &pool_info, nullptr, &command_pool_);
  if (vk != VK_SUCCESS) {
    error = "vkCreateCommandPool failed: " + VkText(vk);
    return false;
  }
  VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  alloc.commandPool = command_pool_;
  alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  alloc.commandBufferCount = 1;
  vk = fp_.AllocateCommandBuffers(vk_device_, &alloc, &command_buffer_);
  if (vk != VK_SUCCESS) {
    error = "vkAllocateCommandBuffers failed: " + VkText(vk);
    return false;
  }

  binding_.instance = vk_instance_;
  binding_.physicalDevice = vk_physical_device_;
  binding_.device = vk_device_;
  binding_.queueFamilyIndex = queue_family_;
  binding_.queueIndex = 0;
  return true;
}

bool VulkanGraphics::LoadDeviceFunctions(std::string& error) {
  auto load = [this, &error](const char* name, auto& out) {
    out = reinterpret_cast<std::decay_t<decltype(out)>>(vkGetDeviceProcAddr(vk_device_, name));
    if (out == nullptr) {
      error = std::string("missing Vulkan device function: ") + name;
      return false;
    }
    return true;
  };
  return load("vkGetImageMemoryRequirements", fp_.GetImageMemoryRequirements) &&
         load("vkAllocateMemory", fp_.AllocateMemory) &&
         load("vkFreeMemory", fp_.FreeMemory) &&
         load("vkBindImageMemory", fp_.BindImageMemory) &&
         load("vkCreateImageView", fp_.CreateImageView) &&
         load("vkDestroyImageView", fp_.DestroyImageView) &&
         load("vkCreateRenderPass", fp_.CreateRenderPass) &&
         load("vkDestroyRenderPass", fp_.DestroyRenderPass) &&
         load("vkCreateFramebuffer", fp_.CreateFramebuffer) &&
         load("vkDestroyFramebuffer", fp_.DestroyFramebuffer) &&
         load("vkCreateCommandPool", fp_.CreateCommandPool) &&
         load("vkDestroyCommandPool", fp_.DestroyCommandPool) &&
         load("vkAllocateCommandBuffers", fp_.AllocateCommandBuffers) &&
         load("vkResetCommandBuffer", fp_.ResetCommandBuffer) &&
         load("vkBeginCommandBuffer", fp_.BeginCommandBuffer) &&
         load("vkEndCommandBuffer", fp_.EndCommandBuffer) &&
         load("vkCmdBeginRenderPass", fp_.CmdBeginRenderPass) &&
         load("vkCmdEndRenderPass", fp_.CmdEndRenderPass) &&
         load("vkQueueSubmit", fp_.QueueSubmit) &&
         load("vkQueueWaitIdle", fp_.QueueWaitIdle) &&
         load("vkDeviceWaitIdle", fp_.DeviceWaitIdle) &&
         load("vkDestroyDevice", fp_.DestroyDevice);
}

int64_t VulkanGraphics::SelectColorFormat(const std::vector<int64_t>& runtime_formats) {
  const int64_t preferred[] = {
      static_cast<int64_t>(VK_FORMAT_R8G8B8A8_SRGB),
      static_cast<int64_t>(VK_FORMAT_B8G8R8A8_SRGB),
      static_cast<int64_t>(VK_FORMAT_R8G8B8A8_UNORM),
      static_cast<int64_t>(VK_FORMAT_B8G8R8A8_UNORM),
  };
  for (int64_t want : preferred) {
    for (int64_t have : runtime_formats) {
      if (have == want) {
        color_format_ = want;
        return want;
      }
    }
  }
  color_format_ = runtime_formats.empty() ? static_cast<int64_t>(VK_FORMAT_R8G8B8A8_SRGB)
                                          : runtime_formats.front();
  return color_format_;
}

uint32_t VulkanGraphics::FindMemoryType(uint32_t type_bits,
                                        VkMemoryPropertyFlags properties) const {
  VkPhysicalDeviceMemoryProperties memory_properties{};
  vkGetPhysicalDeviceMemoryProperties(vk_physical_device_, &memory_properties);
  for (uint32_t i = 0; i < memory_properties.memoryTypeCount; ++i) {
    if ((type_bits & (1u << i)) != 0 &&
        (memory_properties.memoryTypes[i].propertyFlags & properties) == properties) {
      return i;
    }
  }
  return UINT32_MAX;
}

bool VulkanGraphics::CreateSwapchainImages(XrSwapchain swapchain, uint32_t width, uint32_t height,
                                           std::string& error) {
  if (render_pass_ == VK_NULL_HANDLE) {
    VkAttachmentDescription attachment{};
    attachment.format = static_cast<VkFormat>(color_format_);
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    VkAttachmentReference reference{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &reference;
    VkRenderPassCreateInfo render_pass_info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    render_pass_info.attachmentCount = 1;
    render_pass_info.pAttachments = &attachment;
    render_pass_info.subpassCount = 1;
    render_pass_info.pSubpasses = &subpass;
    VkResult vk = fp_.CreateRenderPass(vk_device_, &render_pass_info, nullptr, &render_pass_);
    if (vk != VK_SUCCESS) {
      error = "vkCreateRenderPass failed: " + VkText(vk);
      return false;
    }
  }

  uint32_t count = 0;
  XrResult r = xrEnumerateSwapchainImages(swapchain, 0, &count, nullptr);
  if (XR_FAILED(r) || count == 0) {
    error = "xrEnumerateSwapchainImages (count) failed";
    return false;
  }
  std::vector<XrSwapchainImageVulkanKHR> images(count);
  for (auto& image : images) {
    image.type = XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR;
    image.next = nullptr;
    image.image = VK_NULL_HANDLE;
  }
  r = xrEnumerateSwapchainImages(swapchain, count, &count,
                                 reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data()));
  if (XR_FAILED(r)) {
    error = "xrEnumerateSwapchainImages failed";
    return false;
  }

  Target target;
  target.swapchain = swapchain;
  target.width = width;
  target.height = height;
  const VkFormat format = static_cast<VkFormat>(color_format_);
  for (uint32_t i = 0; i < count; ++i) {
    VkMemoryRequirements requirements{};
    fp_.GetImageMemoryRequirements(vk_device_, images[i].image, &requirements);
    const uint32_t type_index =
        FindMemoryType(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type_index == UINT32_MAX) {
      error = "no device-local Vulkan memory type for swapchain image";
      return false;
    }
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = requirements.size;
    alloc.memoryTypeIndex = type_index;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkResult vk = fp_.AllocateMemory(vk_device_, &alloc, nullptr, &memory);
    if (vk != VK_SUCCESS) {
      error = "vkAllocateMemory failed: " + VkText(vk);
      return false;
    }
    vk = fp_.BindImageMemory(vk_device_, images[i].image, memory, 0);
    if (vk != VK_SUCCESS) {
      fp_.FreeMemory(vk_device_, memory, nullptr);
      error = "vkBindImageMemory failed: " + VkText(vk);
      return false;
    }

    VkImageViewCreateInfo view_info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view_info.image = images[i].image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = format;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.layerCount = 1;
    VkImageView view = VK_NULL_HANDLE;
    vk = fp_.CreateImageView(vk_device_, &view_info, nullptr, &view);
    if (vk != VK_SUCCESS) {
      fp_.FreeMemory(vk_device_, memory, nullptr);
      error = "vkCreateImageView failed: " + VkText(vk);
      return false;
    }
    VkFramebufferCreateInfo framebuffer_info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    framebuffer_info.renderPass = render_pass_;
    framebuffer_info.attachmentCount = 1;
    framebuffer_info.pAttachments = &view;
    framebuffer_info.width = width;
    framebuffer_info.height = height;
    framebuffer_info.layers = 1;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    vk = fp_.CreateFramebuffer(vk_device_, &framebuffer_info, nullptr, &framebuffer);
    if (vk != VK_SUCCESS) {
      fp_.DestroyImageView(vk_device_, view, nullptr);
      fp_.FreeMemory(vk_device_, memory, nullptr);
      error = "vkCreateFramebuffer failed: " + VkText(vk);
      return false;
    }

    target.images.push_back(images[i].image);
    target.memories.push_back(memory);
    target.views.push_back(view);
    target.framebuffers.push_back(framebuffer);
  }
  targets_.push_back(std::move(target));
  return true;
}

bool VulkanGraphics::ClearImage(XrSwapchain swapchain, uint32_t image_index, const float rgba[4],
                                std::string& error) {
  for (auto& target : targets_) {
    if (target.swapchain != swapchain) {
      continue;
    }
    if (image_index >= target.framebuffers.size()) {
      error = "swapchain image index out of range";
      return false;
    }
    VkResult vk = fp_.ResetCommandBuffer(command_buffer_, 0);
    if (vk != VK_SUCCESS) {
      error = "vkResetCommandBuffer failed: " + VkText(vk);
      return false;
    }
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vk = fp_.BeginCommandBuffer(command_buffer_, &begin);
    if (vk != VK_SUCCESS) {
      error = "vkBeginCommandBuffer failed: " + VkText(vk);
      return false;
    }
    VkClearValue clear{};
    for (int i = 0; i < 4; ++i) {
      clear.color.float32[i] = rgba[i];
    }
    VkRenderPassBeginInfo pass_begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass_begin.renderPass = render_pass_;
    pass_begin.framebuffer = target.framebuffers[image_index];
    pass_begin.renderArea.offset.x = 0;
    pass_begin.renderArea.offset.y = 0;
    pass_begin.renderArea.extent.width = target.width;
    pass_begin.renderArea.extent.height = target.height;
    pass_begin.clearValueCount = 1;
    pass_begin.pClearValues = &clear;
    fp_.CmdBeginRenderPass(command_buffer_, &pass_begin, VK_SUBPASS_CONTENTS_INLINE);
    fp_.CmdEndRenderPass(command_buffer_);
    vk = fp_.EndCommandBuffer(command_buffer_);
    if (vk != VK_SUCCESS) {
      error = "vkEndCommandBuffer failed: " + VkText(vk);
      return false;
    }
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &command_buffer_;
    vk = fp_.QueueSubmit(queue_, 1, &submit, VK_NULL_HANDLE);
    if (vk != VK_SUCCESS) {
      error = "vkQueueSubmit failed: " + VkText(vk);
      return false;
    }
    vk = fp_.QueueWaitIdle(queue_);
    if (vk != VK_SUCCESS) {
      error = "vkQueueWaitIdle failed: " + VkText(vk);
      return false;
    }
    return true;
  }
  error = "clear on unknown swapchain";
  return false;
}

void VulkanGraphics::Shutdown() {
  if (vk_device_ != VK_NULL_HANDLE) {
    fp_.DeviceWaitIdle(vk_device_);
    for (auto& target : targets_) {
      for (VkFramebuffer framebuffer : target.framebuffers) {
        fp_.DestroyFramebuffer(vk_device_, framebuffer, nullptr);
      }
      for (VkImageView view : target.views) {
        fp_.DestroyImageView(vk_device_, view, nullptr);
      }
      for (VkDeviceMemory memory : target.memories) {
        fp_.FreeMemory(vk_device_, memory, nullptr);
      }
    }
    targets_.clear();
    if (command_pool_ != VK_NULL_HANDLE) {
      fp_.DestroyCommandPool(vk_device_, command_pool_, nullptr);
      command_pool_ = VK_NULL_HANDLE;
    }
    if (render_pass_ != VK_NULL_HANDLE) {
      fp_.DestroyRenderPass(vk_device_, render_pass_, nullptr);
      render_pass_ = VK_NULL_HANDLE;
    }
    fp_.DestroyDevice(vk_device_, nullptr);
    vk_device_ = VK_NULL_HANDLE;
  }
  if (vk_instance_ != VK_NULL_HANDLE) {
    vkDestroyInstance(vk_instance_, nullptr);
    vk_instance_ = VK_NULL_HANDLE;
  }
}

}  // namespace

std::vector<const char*> GraphicsInstanceExtensions() {
  return {XR_KHR_VULKAN_ENABLE_EXTENSION_NAME};
}

std::unique_ptr<Graphics> CreateGraphics(XrInstance instance, XrSystemId system_id,
                                         std::string& error) {
  auto graphics = std::make_unique<VulkanGraphics>();
  if (!graphics->Init(instance, system_id, error)) {
    return nullptr;
  }
  return graphics;
}

}  // namespace wuhu::vr
