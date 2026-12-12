#include <rex/platform.h>

#if REX_PLATFORM_ANDROID
#include <cstdlib>
#include <sys/system_properties.h>

namespace rex {

int GetAndroidAPILevel() {
  char value[PROP_VALUE_MAX] = {};
  const int length = __system_property_get("ro.build.version.sdk", value);
  if (length <= 0) {
    return 0;
  }

  char* end = nullptr;
  const long api = std::strtol(value, &end, 10);
  if (end == value || *end != '\0' || api <= 0 || api > 1000) {
    return 0;
  }
  return static_cast<int>(api);
}

}  // namespace rex
#endif
