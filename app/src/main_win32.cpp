#include "hello_vr.h"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace wuhu::vr {

void LogLine(const char* line) {
  std::fputs(line, stdout);
  std::fputc('\n', stdout);
  std::fflush(stdout);
}

}  // namespace wuhu::vr

int main(int argc, char** argv) {
  wuhu::vr::RunOptions options;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--help" || arg == "-h") {
      std::printf(
          "Usage: wuhu_hello_vr [--frames N] [--log-every N] [--timeout-seconds N]\n"
          "  --frames N          stop after N rendered frames (0 = run until the runtime ends)\n"
          "  --log-every N       log head and controller state every N frames (default 72)\n"
          "  --timeout-seconds N fail if the run takes longer than N seconds (0 = no timeout)\n"
          "Set XR_RUNTIME_JSON to a runtime manifest to select an OpenXR runtime without\n"
          "changing the system registry.\n");
      return 0;
    }
    if (arg == "--frames" && i + 1 < argc) {
      options.max_frames = std::strtoull(argv[++i], nullptr, 10);
    } else if (arg == "--log-every" && i + 1 < argc) {
      options.log_every = static_cast<uint32_t>(std::strtoul(argv[++i], nullptr, 10));
    } else if (arg == "--timeout-seconds" && i + 1 < argc) {
      options.timeout_seconds = static_cast<uint32_t>(std::strtoul(argv[++i], nullptr, 10));
    } else {
      std::fprintf(stderr, "unknown argument: %s\nUse --help for usage.\n", arg.c_str());
      return 2;
    }
  }
  wuhu::vr::LoaderInit loader;
  return wuhu::vr::RunHelloVr(options, loader);
}
