#include "hello_vr.h"

#include "platform.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <unknwn.h>
#include <d3d11.h>
#elif defined(__ANDROID__)
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/window.h>
#include <jni.h>
#include <vulkan/vulkan.h>
#endif
#include <openxr/openxr_platform.h>

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace wuhu::vr {
namespace {

constexpr float kLeftEyeColor[4] = {0.05f, 0.15f, 0.40f, 1.0f};
constexpr float kRightEyeColor[4] = {0.40f, 0.12f, 0.05f, 1.0f};

void Log(const char* fmt, ...) {
  char buffer[1024];
  va_list args;
  va_start(args, fmt);
  std::vsnprintf(buffer, sizeof(buffer), fmt, args);
  va_end(args);
  LogLine(buffer);
}

std::string ResultText(XrInstance instance, XrResult result) {
  char buffer[XR_MAX_RESULT_STRING_SIZE];
  if (instance != XR_NULL_HANDLE && XR_SUCCEEDED(xrResultToString(instance, result, buffer))) {
    return buffer;
  }
  std::snprintf(buffer, sizeof(buffer), "XrResult %d", static_cast<int>(result));
  return buffer;
}

XrPosef IdentityPose() {
  XrPosef pose{};
  pose.orientation.w = 1.0f;
  return pose;
}

const char* SessionStateName(XrSessionState state) {
  switch (state) {
    case XR_SESSION_STATE_IDLE:
      return "IDLE";
    case XR_SESSION_STATE_READY:
      return "READY";
    case XR_SESSION_STATE_SYNCHRONIZED:
      return "SYNCHRONIZED";
    case XR_SESSION_STATE_VISIBLE:
      return "VISIBLE";
    case XR_SESSION_STATE_FOCUSED:
      return "FOCUSED";
    case XR_SESSION_STATE_STOPPING:
      return "STOPPING";
    case XR_SESSION_STATE_LOSS_PENDING:
      return "LOSS_PENDING";
    case XR_SESSION_STATE_EXITING:
      return "EXITING";
    default:
      return "UNKNOWN";
  }
}

const char* BlendModeName(XrEnvironmentBlendMode mode) {
  switch (mode) {
    case XR_ENVIRONMENT_BLEND_MODE_OPAQUE:
      return "OPAQUE";
    case XR_ENVIRONMENT_BLEND_MODE_ADDITIVE:
      return "ADDITIVE";
    case XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND:
      return "ALPHA_BLEND";
    default:
      return "UNKNOWN";
  }
}

class HelloVrApp {
 public:
  explicit HelloVrApp(const RunOptions& options)
      : options_(options), log_every_(options.log_every == 0 ? 1 : options.log_every) {}

  ~HelloVrApp() { Cleanup(); }

  int Run(const LoaderInit& loader, StopCheck stop_check, void* stop_user_data) {
    std::string error;
    if (!InitializeLoader(loader, error) || !CreateInstance(error) ||
        !CreateSystemAndGraphics(error) || !CreateSession(error) || !CreateActions(error)) {
      Log("setup failed: %s", error.c_str());
      return 1;
    }

    const auto start_time = std::chrono::steady_clock::now();
    bool timed_out = false;
    while (!exit_requested_) {
      if (stop_check != nullptr && stop_check(stop_user_data)) {
        Log("stop requested by platform");
        break;
      }
      PollEvents();
      if (exit_requested_) {
        break;
      }
      if (!session_running_) {
        if (TimedOut(start_time)) {
          timed_out = true;
          Log("timeout waiting for a running session");
          break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        continue;
      }
      if (options_.max_frames != 0 && rendered_frames_ >= options_.max_frames) {
        Log("frame limit reached: %llu frames",
            static_cast<unsigned long long>(rendered_frames_));
        break;
      }
      RenderFrame();
      if (TimedOut(start_time)) {
        timed_out = true;
        Log("timeout after %llu frames", static_cast<unsigned long long>(rendered_frames_));
        break;
      }
    }
    Log("summary: rendered_frames=%llu", static_cast<unsigned long long>(rendered_frames_));
    return (failed_ || timed_out) ? 1 : 0;
  }

 private:
  bool TimedOut(const std::chrono::steady_clock::time_point& start_time) const {
    if (options_.timeout_seconds == 0) {
      return false;
    }
    return std::chrono::steady_clock::now() - start_time >
           std::chrono::seconds(options_.timeout_seconds);
  }

  bool InitializeLoader(const LoaderInit& loader, std::string& error) {
#if defined(__ANDROID__)
    if (loader.java_vm == nullptr || loader.android_context == nullptr) {
      error = "missing Android loader context";
      return false;
    }
    PFN_xrVoidFunction fn = nullptr;
    XrResult r = xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR", &fn);
    if (XR_FAILED(r) || fn == nullptr) {
      error = "xrInitializeLoaderKHR is not available";
      return false;
    }
    XrLoaderInitInfoAndroidKHR init_info{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
    init_info.applicationVM = loader.java_vm;
    init_info.applicationContext = loader.android_context;
    r = reinterpret_cast<PFN_xrInitializeLoaderKHR>(fn)(
        reinterpret_cast<const XrLoaderInitInfoBaseHeaderKHR*>(&init_info));
    if (XR_FAILED(r)) {
      error = "xrInitializeLoaderKHR failed: " + ResultText(XR_NULL_HANDLE, r);
      return false;
    }
    Log("loader initialized");
#else
    (void)loader;
    (void)error;
#endif
    return true;
  }

  bool CreateInstance(std::string& error) {
    std::vector<const char*> extensions = GraphicsInstanceExtensions();
    XrApplicationInfo application_info{};
    std::snprintf(application_info.applicationName, sizeof(application_info.applicationName),
                  "%s", "Wuhu Hello VR");
    application_info.applicationVersion = 1;
    std::snprintf(application_info.engineName, sizeof(application_info.engineName), "%s",
                  "WuhuSportsVR");
    application_info.engineVersion = 1;
    application_info.apiVersion = XR_API_VERSION_1_0;

    XrInstanceCreateInfo create_info{XR_TYPE_INSTANCE_CREATE_INFO};
    create_info.applicationInfo = application_info;
    create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    create_info.enabledExtensionNames = extensions.data();
    XrResult r = xrCreateInstance(&create_info, &instance_);
    if (XR_FAILED(r)) {
      Log("xrCreateInstance failed: %s", ResultText(XR_NULL_HANDLE, r).c_str());
      LogAvailableInstanceExtensions();
      error = "xrCreateInstance failed";
      return false;
    }
    Log("instance created (graphics extension: %s)",
        extensions.empty() ? "none" : extensions.front());

    XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};
    r = xrGetInstanceProperties(instance_, &props);
    if (XR_SUCCEEDED(r)) {
      Log("runtime=\"%s\" version=%u.%u.%u", props.runtimeName,
          XR_VERSION_MAJOR(props.runtimeVersion), XR_VERSION_MINOR(props.runtimeVersion),
          XR_VERSION_PATCH(props.runtimeVersion));
    }
    return true;
  }

  void LogAvailableInstanceExtensions() {
    uint32_t count = 0;
    if (XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr, 0, &count, nullptr))) {
      return;
    }
    std::vector<XrExtensionProperties> props(count);
    for (auto& prop : props) {
      prop.type = XR_TYPE_EXTENSION_PROPERTIES;
      prop.next = nullptr;
    }
    if (XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr, count, &count, props.data()))) {
      return;
    }
    std::string names;
    for (uint32_t i = 0; i < count; ++i) {
      if (!names.empty()) {
        names += ", ";
      }
      names += props[i].extensionName;
    }
    Log("available instance extensions: %s", names.c_str());
  }

  bool CreateSystemAndGraphics(std::string& error) {
    XrSystemGetInfo system_info{XR_TYPE_SYSTEM_GET_INFO};
    system_info.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XrResult r = xrGetSystem(instance_, &system_info, &system_id_);
    if (XR_FAILED(r)) {
      error = "xrGetSystem failed: " + ResultText(instance_, r);
      return false;
    }
    XrSystemProperties props{XR_TYPE_SYSTEM_PROPERTIES};
    r = xrGetSystemProperties(instance_, system_id_, &props);
    if (XR_SUCCEEDED(r)) {
      Log("system=\"%s\" vendor=%u tracking(position=%d orientation=%d)", props.systemName,
          props.vendorId, props.trackingProperties.positionTracking,
          props.trackingProperties.orientationTracking);
    }

    uint32_t config_count = 0;
    r = xrEnumerateViewConfigurations(instance_, system_id_, 0, &config_count, nullptr);
    if (XR_FAILED(r) || config_count == 0) {
      error = "no view configurations";
      return false;
    }
    std::vector<XrViewConfigurationType> configs(config_count);
    r = xrEnumerateViewConfigurations(instance_, system_id_, config_count, &config_count,
                                      configs.data());
    if (XR_FAILED(r)) {
      error = "xrEnumerateViewConfigurations failed: " + ResultText(instance_, r);
      return false;
    }
    bool has_stereo = false;
    for (XrViewConfigurationType config : configs) {
      if (config == XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO) {
        has_stereo = true;
      }
    }
    if (!has_stereo) {
      error = "runtime has no PRIMARY_STEREO view configuration";
      return false;
    }
    view_config_ = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;

    graphics_ = CreateGraphics(instance_, system_id_, error);
    if (!graphics_) {
      return false;
    }
    Log("graphics device ready");
    return true;
  }

  bool CreateSession(std::string& error) {
    XrSessionCreateInfo session_info{XR_TYPE_SESSION_CREATE_INFO};
    session_info.next = graphics_->Binding();
    session_info.systemId = system_id_;
    XrResult r = xrCreateSession(instance_, &session_info, &session_);
    if (XR_FAILED(r)) {
      error = "xrCreateSession failed: " + ResultText(instance_, r);
      return false;
    }

    XrReferenceSpaceCreateInfo space_info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    space_info.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    space_info.poseInReferenceSpace = IdentityPose();
    r = xrCreateReferenceSpace(session_, &space_info, &local_space_);
    if (XR_FAILED(r)) {
      error = "xrCreateReferenceSpace failed: " + ResultText(instance_, r);
      return false;
    }

    uint32_t blend_count = 0;
    r = xrEnumerateEnvironmentBlendModes(instance_, system_id_, view_config_, 0, &blend_count,
                                         nullptr);
    std::vector<XrEnvironmentBlendMode> blend_modes;
    if (XR_SUCCEEDED(r) && blend_count > 0) {
      blend_modes.resize(blend_count);
      r = xrEnumerateEnvironmentBlendModes(instance_, system_id_, view_config_, blend_count,
                                           &blend_count, blend_modes.data());
      if (XR_FAILED(r)) {
        blend_modes.clear();
      }
    }
    blend_mode_ = blend_modes.empty() ? XR_ENVIRONMENT_BLEND_MODE_OPAQUE : blend_modes.front();
    for (XrEnvironmentBlendMode mode : blend_modes) {
      if (mode == XR_ENVIRONMENT_BLEND_MODE_OPAQUE) {
        blend_mode_ = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
      }
    }
    std::string blend_text;
    for (XrEnvironmentBlendMode mode : blend_modes) {
      if (!blend_text.empty()) {
        blend_text += ",";
      }
      blend_text += BlendModeName(mode);
    }
    Log("blend modes=[%s] chosen=%s", blend_text.c_str(), BlendModeName(blend_mode_));

    uint32_t format_count = 0;
    r = xrEnumerateSwapchainFormats(session_, 0, &format_count, nullptr);
    if (XR_FAILED(r) || format_count == 0) {
      error = "xrEnumerateSwapchainFormats failed: " + ResultText(instance_, r);
      return false;
    }
    std::vector<int64_t> formats(format_count);
    r = xrEnumerateSwapchainFormats(session_, format_count, &format_count, formats.data());
    if (XR_FAILED(r)) {
      error = "xrEnumerateSwapchainFormats (list) failed: " + ResultText(instance_, r);
      return false;
    }
    std::string format_text;
    for (int64_t format : formats) {
      char buffer[32];
      std::snprintf(buffer, sizeof(buffer), "%s0x%llx", format_text.empty() ? "" : ",",
                    static_cast<unsigned long long>(format));
      format_text += buffer;
    }
    color_format_ = graphics_->SelectColorFormat(formats);
    Log("swapchain formats=[%s] chosen=0x%llx", format_text.c_str(),
        static_cast<unsigned long long>(color_format_));

    uint32_t view_count = 0;
    r = xrEnumerateViewConfigurationViews(instance_, system_id_, view_config_, 0, &view_count,
                                          nullptr);
    if (XR_FAILED(r) || view_count != 2) {
      error = "expected two views for PRIMARY_STEREO";
      return false;
    }
    std::vector<XrViewConfigurationView> views(view_count);
    for (auto& view : views) {
      view.type = XR_TYPE_VIEW_CONFIGURATION_VIEW;
      view.next = nullptr;
    }
    r = xrEnumerateViewConfigurationViews(instance_, system_id_, view_config_, view_count,
                                          &view_count, views.data());
    if (XR_FAILED(r)) {
      error = "xrEnumerateViewConfigurationViews failed: " + ResultText(instance_, r);
      return false;
    }
    for (uint32_t i = 0; i < view_count; ++i) {
      swapchain_width_[i] = views[i].recommendedImageRectWidth;
      swapchain_height_[i] = views[i].recommendedImageRectHeight;
      XrSwapchainCreateInfo sc_info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
      sc_info.usageFlags = static_cast<XrSwapchainUsageFlags>(graphics_->SwapchainUsageFlags());
      sc_info.format = color_format_;
      sc_info.sampleCount = 1;
      sc_info.width = swapchain_width_[i];
      sc_info.height = swapchain_height_[i];
      sc_info.faceCount = 1;
      sc_info.arraySize = 1;
      sc_info.mipCount = 1;
      r = xrCreateSwapchain(session_, &sc_info, &swapchain_[i]);
      if (XR_FAILED(r)) {
        error = "xrCreateSwapchain failed: " + ResultText(instance_, r);
        return false;
      }
      if (!graphics_->CreateSwapchainImages(swapchain_[i], swapchain_width_[i],
                                            swapchain_height_[i], error)) {
        return false;
      }
    }
    Log("eye swapchains: %ux%u and %ux%u", swapchain_width_[0], swapchain_height_[0],
        swapchain_width_[1], swapchain_height_[1]);
    return true;
  }

  XrPath PathOf(const std::string& text) const {
    XrPath path = XR_NULL_PATH;
    if (XR_FAILED(xrStringToPath(instance_, text.c_str(), &path))) {
      return XR_NULL_PATH;
    }
    return path;
  }

  bool CreateAction(const char* name, const char* localized, XrActionType type, XrAction* out,
                    std::string& error) {
    XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
    std::snprintf(info.actionName, sizeof(info.actionName), "%s", name);
    std::snprintf(info.localizedActionName, sizeof(info.localizedActionName), "%s", localized);
    info.actionType = type;
    info.countSubactionPaths = 2;
    info.subactionPaths = hand_path_;
    XrResult r = xrCreateAction(action_set_, &info, out);
    if (XR_FAILED(r)) {
      error = std::string("xrCreateAction(") + name + ") failed: " + ResultText(instance_, r);
      return false;
    }
    return true;
  }

  bool CreateActions(std::string& error) {
    static const char* const kHandPaths[2] = {"/user/hand/left", "/user/hand/right"};
    static const char* const kHandNames[2] = {"left", "right"};
    for (uint32_t hand = 0; hand < 2; ++hand) {
      hand_path_[hand] = PathOf(kHandPaths[hand]);
      if (hand_path_[hand] == XR_NULL_PATH) {
        error = "hand path not found";
        return false;
      }
    }

    XrActionSetCreateInfo set_info{XR_TYPE_ACTION_SET_CREATE_INFO};
    std::snprintf(set_info.actionSetName, sizeof(set_info.actionSetName), "%s", "hello");
    std::snprintf(set_info.localizedActionSetName, sizeof(set_info.localizedActionSetName), "%s",
                  "Hello VR");
    XrResult r = xrCreateActionSet(instance_, &set_info, &action_set_);
    if (XR_FAILED(r)) {
      error = "xrCreateActionSet failed: " + ResultText(instance_, r);
      return false;
    }
    if (!CreateAction("trigger", "Trigger", XR_ACTION_TYPE_FLOAT_INPUT, &trigger_, error) ||
        !CreateAction("grip_pose", "Grip pose", XR_ACTION_TYPE_POSE_INPUT, &grip_pose_, error) ||
        !CreateAction("aim_pose", "Aim pose", XR_ACTION_TYPE_POSE_INPUT, &aim_pose_, error)) {
      return false;
    }

    std::vector<XrActionSuggestedBinding> touch;
    for (uint32_t hand = 0; hand < 2; ++hand) {
      const std::string base = std::string("/user/hand/") + kHandNames[hand] + "/input/";
      touch.push_back({trigger_, PathOf(base + "trigger/value")});
      touch.push_back({grip_pose_, PathOf(base + "grip/pose")});
      touch.push_back({aim_pose_, PathOf(base + "aim/pose")});
    }
    XrInteractionProfileSuggestedBinding touch_info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    touch_info.interactionProfile = PathOf("/interaction_profiles/oculus/touch_controller");
    touch_info.countSuggestedBindings = static_cast<uint32_t>(touch.size());
    touch_info.suggestedBindings = touch.data();
    r = xrSuggestInteractionProfileBindings(instance_, &touch_info);
    if (XR_FAILED(r)) {
      error = "touch controller bindings failed: " + ResultText(instance_, r);
      return false;
    }

    std::vector<XrActionSuggestedBinding> simple;
    for (uint32_t hand = 0; hand < 2; ++hand) {
      const std::string base = std::string("/user/hand/") + kHandNames[hand] + "/input/";
      simple.push_back({grip_pose_, PathOf(base + "grip/pose")});
      simple.push_back({aim_pose_, PathOf(base + "aim/pose")});
    }
    XrInteractionProfileSuggestedBinding simple_info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    simple_info.interactionProfile = PathOf("/interaction_profiles/khr/simple_controller");
    simple_info.countSuggestedBindings = static_cast<uint32_t>(simple.size());
    simple_info.suggestedBindings = simple.data();
    r = xrSuggestInteractionProfileBindings(instance_, &simple_info);
    if (XR_FAILED(r)) {
      Log("simple controller bindings not accepted: %s", ResultText(instance_, r).c_str());
    } else {
      Log("simple controller bindings accepted");
    }

    for (uint32_t hand = 0; hand < 2; ++hand) {
      XrActionSpaceCreateInfo space_info{XR_TYPE_ACTION_SPACE_CREATE_INFO};
      space_info.action = grip_pose_;
      space_info.subactionPath = hand_path_[hand];
      space_info.poseInActionSpace = IdentityPose();
      r = xrCreateActionSpace(session_, &space_info, &grip_space_[hand]);
      if (XR_FAILED(r)) {
        error = "xrCreateActionSpace(grip) failed: " + ResultText(instance_, r);
        return false;
      }
      space_info.action = aim_pose_;
      r = xrCreateActionSpace(session_, &space_info, &aim_space_[hand]);
      if (XR_FAILED(r)) {
        error = "xrCreateActionSpace(aim) failed: " + ResultText(instance_, r);
        return false;
      }
    }

    XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    attach.countActionSets = 1;
    attach.actionSets = &action_set_;
    r = xrAttachSessionActionSets(session_, &attach);
    if (XR_FAILED(r)) {
      error = "xrAttachSessionActionSets failed: " + ResultText(instance_, r);
      return false;
    }
    Log("action set attached (trigger float, grip and aim poses)");
    return true;
  }

  void PollEvents() {
    for (;;) {
      XrEventDataBuffer event{};
      event.type = XR_TYPE_EVENT_DATA_BUFFER;
      XrResult r = xrPollEvent(instance_, &event);
      if (r == XR_EVENT_UNAVAILABLE) {
        break;
      }
      if (XR_FAILED(r)) {
        Log("xrPollEvent failed: %s", ResultText(instance_, r).c_str());
        failed_ = true;
        exit_requested_ = true;
        break;
      }
      switch (event.type) {
        case XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED: {
          const auto* changed = reinterpret_cast<const XrEventDataSessionStateChanged*>(&event);
          HandleSessionState(changed->state);
          break;
        }
        case XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING:
          Log("event: instance loss pending");
          failed_ = true;
          exit_requested_ = true;
          break;
        case XR_TYPE_EVENT_DATA_EVENTS_LOST:
          Log("event: events lost");
          break;
        default:
          break;
      }
    }
  }

  void HandleSessionState(XrSessionState state) {
    Log("session state=%s", SessionStateName(state));
    switch (state) {
      case XR_SESSION_STATE_READY: {
        XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};
        begin.primaryViewConfigurationType = view_config_;
        XrResult r = xrBeginSession(session_, &begin);
        if (XR_FAILED(r)) {
          Log("xrBeginSession failed: %s", ResultText(instance_, r).c_str());
          failed_ = true;
          exit_requested_ = true;
          return;
        }
        session_running_ = true;
        break;
      }
      case XR_SESSION_STATE_STOPPING: {
        if (session_running_) {
          XrResult r = xrEndSession(session_);
          if (XR_FAILED(r)) {
            Log("xrEndSession failed: %s", ResultText(instance_, r).c_str());
          }
        }
        session_running_ = false;
        break;
      }
      case XR_SESSION_STATE_EXITING:
        exit_requested_ = true;
        break;
      case XR_SESSION_STATE_LOSS_PENDING:
        failed_ = true;
        exit_requested_ = true;
        break;
      default:
        break;
    }
  }

  void RenderFrame() {
    XrFrameWaitInfo wait_info{XR_TYPE_FRAME_WAIT_INFO};
    XrFrameState frame_state{XR_TYPE_FRAME_STATE};
    XrResult r = xrWaitFrame(session_, &wait_info, &frame_state);
    if (XR_FAILED(r)) {
      Log("xrWaitFrame failed: %s", ResultText(instance_, r).c_str());
      failed_ = true;
      exit_requested_ = true;
      return;
    }
    XrFrameBeginInfo begin_info{XR_TYPE_FRAME_BEGIN_INFO};
    r = xrBeginFrame(session_, &begin_info);
    if (XR_FAILED(r)) {
      Log("xrBeginFrame failed: %s", ResultText(instance_, r).c_str());
      return;
    }

    XrActiveActionSet active{action_set_, XR_NULL_PATH};
    XrActionsSyncInfo sync_info{XR_TYPE_ACTIONS_SYNC_INFO};
    sync_info.countActiveActionSets = 1;
    sync_info.activeActionSets = &active;
    r = xrSyncActions(session_, &sync_info);
    if (XR_FAILED(r)) {
      Log("xrSyncActions failed: %s", ResultText(instance_, r).c_str());
    }

    XrViewLocateInfo view_locate{XR_TYPE_VIEW_LOCATE_INFO};
    view_locate.viewConfigurationType = view_config_;
    view_locate.displayTime = frame_state.predictedDisplayTime;
    view_locate.space = local_space_;
    XrViewState view_state{XR_TYPE_VIEW_STATE};
    XrView views[2] = {};
    views[0].type = XR_TYPE_VIEW;
    views[1].type = XR_TYPE_VIEW;
    uint32_t view_count = 0;
    r = xrLocateViews(session_, &view_locate, &view_state, 2, &view_count, views);
    if (XR_FAILED(r)) {
      Log("xrLocateViews failed: %s", ResultText(instance_, r).c_str());
    }
    const bool views_valid =
        XR_SUCCEEDED(r) && view_count == 2 &&
        (view_state.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT) != 0 &&
        (view_state.viewStateFlags & XR_VIEW_STATE_POSITION_VALID_BIT) != 0;

    XrVector3f hand_pos[2] = {};
    bool hand_valid[2] = {false, false};
    float trigger_value[2] = {0.0f, 0.0f};
    for (uint32_t hand = 0; hand < 2; ++hand) {
      XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
      r = xrLocateSpace(grip_space_[hand], local_space_, frame_state.predictedDisplayTime,
                        &location);
      if (XR_SUCCEEDED(r) &&
          (location.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) != 0 &&
          (location.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) != 0) {
        hand_valid[hand] = true;
        hand_pos[hand] = location.pose.position;
      }
      XrActionStateGetInfo get_info{XR_TYPE_ACTION_STATE_GET_INFO};
      get_info.action = trigger_;
      get_info.subactionPath = hand_path_[hand];
      XrActionStateFloat trigger_state{XR_TYPE_ACTION_STATE_FLOAT};
      r = xrGetActionStateFloat(session_, &get_info, &trigger_state);
      if (XR_SUCCEEDED(r) && trigger_state.isActive == XR_TRUE) {
        trigger_value[hand] = trigger_state.currentState;
      }
    }

    const bool should_render = frame_state.shouldRender == XR_TRUE && views_valid;
    bool rendered_ok = should_render;
    if (should_render) {
      for (uint32_t eye = 0; eye < 2 && rendered_ok; ++eye) {
        uint32_t image_index = 0;
        XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        r = xrAcquireSwapchainImage(swapchain_[eye], &acquire, &image_index);
        if (XR_FAILED(r)) {
          Log("xrAcquireSwapchainImage failed: %s", ResultText(instance_, r).c_str());
          rendered_ok = false;
          failed_ = true;
          break;
        }
        XrSwapchainImageWaitInfo image_wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        image_wait.timeout = XR_INFINITE_DURATION;
        r = xrWaitSwapchainImage(swapchain_[eye], &image_wait);
        if (r == XR_SUCCESS) {
          std::string clear_error;
          if (!graphics_->ClearImage(swapchain_[eye], image_index,
                                     eye == 0 ? kLeftEyeColor : kRightEyeColor, clear_error)) {
            Log("clear failed: %s", clear_error.c_str());
            rendered_ok = false;
            failed_ = true;
          }
        } else if (r != XR_TIMEOUT_EXPIRED) {
          Log("xrWaitSwapchainImage failed: %s", ResultText(instance_, r).c_str());
          rendered_ok = false;
        }
        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        xrReleaseSwapchainImage(swapchain_[eye], &release);
      }
    }

    XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    XrCompositionLayerProjectionView projected[2] = {};
    const XrCompositionLayerBaseHeader* layers[1] = {nullptr};
    if (rendered_ok) {
      for (uint32_t eye = 0; eye < 2; ++eye) {
        projected[eye].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW;
        projected[eye].next = nullptr;
        projected[eye].pose = views[eye].pose;
        projected[eye].fov = views[eye].fov;
        projected[eye].subImage.swapchain = swapchain_[eye];
        projected[eye].subImage.imageRect.offset.x = 0;
        projected[eye].subImage.imageRect.offset.y = 0;
        projected[eye].subImage.imageRect.extent.width = static_cast<int32_t>(swapchain_width_[eye]);
        projected[eye].subImage.imageRect.extent.height =
            static_cast<int32_t>(swapchain_height_[eye]);
        projected[eye].subImage.imageArrayIndex = 0;
      }
      layer.space = local_space_;
      layer.viewCount = 2;
      layer.views = projected;
      layers[0] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
    }

    XrFrameEndInfo end_info{XR_TYPE_FRAME_END_INFO};
    end_info.displayTime = frame_state.predictedDisplayTime;
    end_info.environmentBlendMode = blend_mode_;
    end_info.layerCount = rendered_ok ? 1 : 0;
    end_info.layers = rendered_ok ? layers : nullptr;
    r = xrEndFrame(session_, &end_info);
    if (XR_FAILED(r)) {
      Log("xrEndFrame failed: %s", ResultText(instance_, r).c_str());
      failed_ = true;
    }

    ++rendered_frames_;
    if (rendered_frames_ == 1 || rendered_frames_ % log_every_ == 0) {
      const XrVector3f head = views_valid ? views[0].pose.position : XrVector3f{0.0f, 0.0f, 0.0f};
      Log("frame %llu head=(%.3f, %.3f, %.3f) left_grip=(%.3f, %.3f, %.3f) left_ok=%d "
          "left_trigger=%.2f right_grip=(%.3f, %.3f, %.3f) right_ok=%d right_trigger=%.2f render=%d",
          static_cast<unsigned long long>(rendered_frames_), head.x, head.y, head.z,
          hand_pos[0].x, hand_pos[0].y, hand_pos[0].z, hand_valid[0] ? 1 : 0, trigger_value[0],
          hand_pos[1].x, hand_pos[1].y, hand_pos[1].z, hand_valid[1] ? 1 : 0, trigger_value[1],
          rendered_ok ? 1 : 0);
    }
  }

  void Cleanup() {
    for (int i = 0; i < 2; ++i) {
      if (aim_space_[i] != XR_NULL_HANDLE) {
        xrDestroySpace(aim_space_[i]);
        aim_space_[i] = XR_NULL_HANDLE;
      }
      if (grip_space_[i] != XR_NULL_HANDLE) {
        xrDestroySpace(grip_space_[i]);
        grip_space_[i] = XR_NULL_HANDLE;
      }
    }
    for (int i = 0; i < 2; ++i) {
      if (swapchain_[i] != XR_NULL_HANDLE) {
        xrDestroySwapchain(swapchain_[i]);
        swapchain_[i] = XR_NULL_HANDLE;
      }
    }
    if (local_space_ != XR_NULL_HANDLE) {
      xrDestroySpace(local_space_);
      local_space_ = XR_NULL_HANDLE;
    }
    if (session_ != XR_NULL_HANDLE) {
      xrDestroySession(session_);
      session_ = XR_NULL_HANDLE;
    }
    if (action_set_ != XR_NULL_HANDLE) {
      xrDestroyActionSet(action_set_);
      action_set_ = XR_NULL_HANDLE;
    }
    graphics_.reset();
    if (instance_ != XR_NULL_HANDLE) {
      xrDestroyInstance(instance_);
      instance_ = XR_NULL_HANDLE;
    }
  }

  RunOptions options_;
  uint32_t log_every_ = 1;
  XrInstance instance_ = XR_NULL_HANDLE;
  XrSystemId system_id_ = XR_NULL_SYSTEM_ID;
  XrSession session_ = XR_NULL_HANDLE;
  XrSpace local_space_ = XR_NULL_HANDLE;
  XrActionSet action_set_ = XR_NULL_HANDLE;
  XrAction trigger_ = XR_NULL_HANDLE;
  XrAction grip_pose_ = XR_NULL_HANDLE;
  XrAction aim_pose_ = XR_NULL_HANDLE;
  XrSpace grip_space_[2] = {XR_NULL_HANDLE, XR_NULL_HANDLE};
  XrSpace aim_space_[2] = {XR_NULL_HANDLE, XR_NULL_HANDLE};
  XrPath hand_path_[2] = {XR_NULL_PATH, XR_NULL_PATH};
  XrSwapchain swapchain_[2] = {XR_NULL_HANDLE, XR_NULL_HANDLE};
  uint32_t swapchain_width_[2] = {0, 0};
  uint32_t swapchain_height_[2] = {0, 0};
  XrViewConfigurationType view_config_ = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
  XrEnvironmentBlendMode blend_mode_ = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
  int64_t color_format_ = 0;
  std::unique_ptr<Graphics> graphics_;
  bool session_running_ = false;
  bool exit_requested_ = false;
  bool failed_ = false;
  uint64_t rendered_frames_ = 0;
};

}  // namespace

int RunHelloVr(const RunOptions& options, const LoaderInit& loader, StopCheck stop_check,
               void* stop_user_data) {
  HelloVrApp app(options);
  return app.Run(loader, stop_check, stop_user_data);
}

}  // namespace wuhu::vr
