#pragma once

#include <cstdint>

namespace wuhu::vr {

struct RunOptions {
  uint64_t max_frames = 0;      // 0 = run until the runtime or the platform ends the session
  uint32_t log_every = 72;      // print a status line every N rendered frames
  uint32_t timeout_seconds = 0; // 0 = no timeout
};

// Platform loader data needed before xrCreateInstance (Android only).
struct LoaderInit {
  void* java_vm = nullptr;
  void* android_context = nullptr;
};

// Polled once per loop iteration. Returns true to stop the loop.
using StopCheck = bool (*)(void* user_data);

// Runs the OpenXR hello VR loop. Returns 0 on an orderly exit, 1 on failure or timeout.
int RunHelloVr(const RunOptions& options, const LoaderInit& loader,
               StopCheck stop_check = nullptr, void* stop_user_data = nullptr);

}  // namespace wuhu::vr
