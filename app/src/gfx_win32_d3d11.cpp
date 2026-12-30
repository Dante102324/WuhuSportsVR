#include "platform.h"

#include <windows.h>
#include <unknwn.h>
#include <d3d11.h>

#include <openxr/openxr_platform.h>

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace wuhu::vr {
namespace {

std::string HrText(HRESULT hr) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "0x%08lX", static_cast<unsigned long>(hr));
  return buffer;
}

class D3D11Graphics final : public Graphics {
 public:
  ~D3D11Graphics() override {
    for (auto& target : targets_) {
      for (ID3D11RenderTargetView* view : target.views) {
        if (view != nullptr) {
          view->Release();
        }
      }
    }
    if (context_ != nullptr) {
      context_->Release();
    }
    if (device_ != nullptr) {
      device_->Release();
    }
  }

  bool Init(XrInstance instance, XrSystemId system_id, std::string& error) {
    PFN_xrVoidFunction fn = nullptr;
    XrResult r = xrGetInstanceProcAddr(instance, "xrGetD3D11GraphicsRequirementsKHR", &fn);
    if (XR_FAILED(r) || fn == nullptr) {
      error = "xrGetD3D11GraphicsRequirementsKHR is not available";
      return false;
    }
    XrGraphicsRequirementsD3D11KHR requirements{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
    r = reinterpret_cast<PFN_xrGetD3D11GraphicsRequirementsKHR>(fn)(instance, system_id,
                                                                    &requirements);
    if (XR_FAILED(r)) {
      char buffer[64];
      std::snprintf(buffer, sizeof(buffer), "xrGetD3D11GraphicsRequirementsKHR failed (%d)",
                    static_cast<int>(r));
      error = buffer;
      return false;
    }

    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
                                   D3D11_SDK_VERSION, &device_, &level, &context_);
    if (FAILED(hr)) {
      error = "D3D11CreateDevice failed: " + HrText(hr);
      return false;
    }
    binding_.device = device_;
    return true;
  }

  const void* Binding() const override { return &binding_; }

  int64_t SelectColorFormat(const std::vector<int64_t>& runtime_formats) override {
    if (runtime_formats.empty()) {
      color_format_ = 0;
      return 0;
    }
    const int64_t preferred[] = {
        static_cast<int64_t>(DXGI_FORMAT_B8G8R8A8_UNORM_SRGB),
        static_cast<int64_t>(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB),
        static_cast<int64_t>(DXGI_FORMAT_B8G8R8A8_UNORM),
        static_cast<int64_t>(DXGI_FORMAT_R8G8B8A8_UNORM),
    };
    for (int64_t want : preferred) {
      for (int64_t have : runtime_formats) {
        if (have == want) {
          color_format_ = want;
          return want;
        }
      }
    }
    color_format_ = runtime_formats.front();
    return color_format_;
  }

  int64_t SwapchainUsageFlags() const override {
    return XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
  }

  bool CreateSwapchainImages(XrSwapchain swapchain, uint32_t width, uint32_t height,
                             std::string& error) override {
    uint32_t count = 0;
    XrResult r = xrEnumerateSwapchainImages(swapchain, 0, &count, nullptr);
    if (XR_FAILED(r) || count == 0) {
      error = "xrEnumerateSwapchainImages (count) failed";
      return false;
    }
    std::vector<XrSwapchainImageD3D11KHR> images(count);
    for (auto& image : images) {
      image.type = XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR;
      image.next = nullptr;
      image.texture = nullptr;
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
    for (uint32_t i = 0; i < count; ++i) {
      D3D11_TEXTURE2D_DESC texture_desc{};
      images[i].texture->GetDesc(&texture_desc);
      D3D11_RENDER_TARGET_VIEW_DESC view_desc{};
      DXGI_FORMAT view_format = texture_desc.Format;
      switch (view_format) {
        case DXGI_FORMAT_R8G8B8A8_TYPELESS:
          view_format = DXGI_FORMAT_R8G8B8A8_UNORM;
          break;
        case DXGI_FORMAT_B8G8R8A8_TYPELESS:
          view_format = DXGI_FORMAT_B8G8R8A8_UNORM;
          break;
        default:
          break;
      }
      if (view_format == DXGI_FORMAT_UNKNOWN) {
        view_format = static_cast<DXGI_FORMAT>(color_format_);
      }
      view_desc.Format = view_format;
      if (texture_desc.ArraySize > 1) {
        view_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
        view_desc.Texture2DArray.MipSlice = 0;
        view_desc.Texture2DArray.FirstArraySlice = 0;
        view_desc.Texture2DArray.ArraySize = 1;
      } else {
        view_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        view_desc.Texture2D.MipSlice = 0;
      }
      ID3D11RenderTargetView* view = nullptr;
      HRESULT hr = device_->CreateRenderTargetView(images[i].texture, &view_desc, &view);
      if (FAILED(hr)) {
        for (ID3D11RenderTargetView* existing : target.views) {
          existing->Release();
        }
        char detail[160];
        std::snprintf(detail, sizeof(detail),
                      "CreateRenderTargetView failed: %s (texture format=0x%x %ux%u array=%u "
                      "mips=%u samples=%u, chosen=0x%llx)",
                      HrText(hr).c_str(), static_cast<unsigned>(texture_desc.Format),
                      texture_desc.Width, texture_desc.Height, texture_desc.ArraySize,
                      texture_desc.MipLevels, texture_desc.SampleDesc.Count,
                      static_cast<unsigned long long>(color_format_));
        error = detail;
        return false;
      }
      target.views.push_back(view);
    }
    targets_.push_back(std::move(target));
    return true;
  }

  bool ClearImage(XrSwapchain swapchain, uint32_t image_index, const float rgba[4],
                  std::string& error) override {
    for (auto& target : targets_) {
      if (target.swapchain != swapchain) {
        continue;
      }
      if (image_index >= target.views.size()) {
        error = "swapchain image index out of range";
        return false;
      }
      ID3D11RenderTargetView* view = target.views[image_index];
      context_->OMSetRenderTargets(1, &view, nullptr);
      D3D11_VIEWPORT viewport{};
      viewport.Width = static_cast<float>(target.width);
      viewport.Height = static_cast<float>(target.height);
      viewport.MinDepth = 0.0f;
      viewport.MaxDepth = 1.0f;
      context_->RSSetViewports(1, &viewport);
      context_->ClearRenderTargetView(view, rgba);
      context_->Flush();
      return true;
    }
    error = "clear on unknown swapchain";
    return false;
  }

 private:
  struct Target {
    XrSwapchain swapchain = XR_NULL_HANDLE;
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<ID3D11RenderTargetView*> views;
  };

  ID3D11Device* device_ = nullptr;
  ID3D11DeviceContext* context_ = nullptr;
  XrGraphicsBindingD3D11KHR binding_{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR, nullptr, nullptr};
  int64_t color_format_ = 0;
  std::vector<Target> targets_;
};

}  // namespace

std::vector<const char*> GraphicsInstanceExtensions() {
  return {XR_KHR_D3D11_ENABLE_EXTENSION_NAME};
}

std::unique_ptr<Graphics> CreateGraphics(XrInstance instance, XrSystemId system_id,
                                         std::string& error) {
  auto graphics = std::make_unique<D3D11Graphics>();
  if (!graphics->Init(instance, system_id, error)) {
    return nullptr;
  }
  return graphics;
}

}  // namespace wuhu::vr
