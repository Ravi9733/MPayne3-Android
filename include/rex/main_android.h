#pragma once

#include <rex/platform.h>

#if REX_PLATFORM_ANDROID
namespace rex {
int GetAndroidAPILevel();
}
#endif
