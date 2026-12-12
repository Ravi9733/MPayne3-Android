#include <cstdio>

#include <rex/settings_registry.h>

#include "base/core_settings.h"

namespace rex {

PerfSettings& GetPerfSettings() {
  static PerfSettings& settings = [] -> PerfSettings& {
    static PerfSettings owner;
    if (auto registered = REX_SETTINGS().Register(owner); !registered) {
      std::fprintf(stderr, "perf settings are not registered, %s\\n",
                   registered.error().message.c_str());
    }
    return owner;
  }();
  return settings;
}

}  // namespace rex
