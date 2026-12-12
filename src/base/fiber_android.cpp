#include <rex/platform.h>
#if REX_PLATFORM_ANDROID && defined(__aarch64__)

#include <rex/platform/thread.h>

#include <cassert>
#include <cstdint>
#include <memory>

// AAPCS64 fiber context switch. Keep this in the C++ translation unit so
// the Android NDK C++ compiler assembles it without enabling CMake ASM.
#if REX_PLATFORM_ANDROID && defined(__aarch64__)
__asm__(R"(
.text
.align 2
.global rex_fiber_switch
.type rex_fiber_switch, %function
rex_fiber_switch:
    stp x19, x20, [sp, #-160]!
    stp x21, x22, [sp, #16]
    stp x23, x24, [sp, #32]
    stp x25, x26, [sp, #48]
    stp x27, x28, [sp, #64]
    stp x29, x30, [sp, #80]
    stp d8, d9, [sp, #96]
    stp d10, d11, [sp, #112]
    stp d12, d13, [sp, #128]
    stp d14, d15, [sp, #144]
    mov x10, sp
    str x10, [x0]
    ldr x9, [x1]
    mov sp, x9
    ldp x19, x20, [sp, #0]
    ldp x21, x22, [sp, #16]
    ldp x23, x24, [sp, #32]
    ldp x25, x26, [sp, #48]
    ldp x27, x28, [sp, #64]
    ldp x29, x30, [sp, #80]
    ldp d8, d9, [sp, #96]
    ldp d10, d11, [sp, #112]
    ldp d12, d13, [sp, #128]
    ldp d14, d15, [sp, #144]
    add sp, sp, #160
    ret
.size rex_fiber_switch, .-rex_fiber_switch
)");
#endif

namespace rex::platform {

extern "C" void rex_fiber_switch(void** from_sp, void** to_sp);

namespace {
thread_local Fiber* g_current_fiber = nullptr;
constexpr size_t kFiberFrameSize = 160;
}

Fiber* Fiber::GetCurrent() {
  return g_current_fiber;
}

Fiber* Fiber::ConvertCurrentThread() {
  auto f = std::make_unique<Fiber>();
  f->is_thread_fiber_ = true;
  g_current_fiber = f.get();
  return f.release();
}

Fiber* Fiber::Create(size_t stack_size, void (*entry)(void*), void* arg) {
  if (!entry || stack_size < 4096) {
    return nullptr;
  }

  auto f = std::make_unique<Fiber>();
  f->entry_ = entry;
  f->arg_ = arg;

  try {
    f->stack_.resize(stack_size);
  } catch (...) {
    return nullptr;
  }

  uintptr_t top =
      reinterpret_cast<uintptr_t>(f->stack_.data() + f->stack_.size());
  top &= ~uintptr_t{15};

  if (top < reinterpret_cast<uintptr_t>(f->stack_.data()) +
                kFiberFrameSize) {
    return nullptr;
  }

  // Frame layout must match fiber_android.S:
  // x19-x30 at slots 0-5, d8-d15 at slots 6-9.
  auto* frame = reinterpret_cast<uintptr_t*>(top - kFiberFrameSize);
  for (size_t i = 0; i < kFiberFrameSize / sizeof(uintptr_t); ++i) {
    frame[i] = 0;
  }

  // x30 is restored as the initial return address by rex_fiber_switch.
  frame[11] = reinterpret_cast<uintptr_t>(&Fiber::Trampoline);
  f->context_.sp = frame;
  return f.release();
}

void Fiber::Trampoline() {
  Fiber* f = g_current_fiber;
  assert(f && f->entry_);
  f->entry_(f->arg_);
}

void Fiber::SwitchTo(Fiber* target) {
  Fiber* from = g_current_fiber;
  assert(from && target && from != target);
  g_current_fiber = target;
  rex_fiber_switch(&from->context_.sp, &target->context_.sp);
}

void Fiber::Destroy() {
  if (is_thread_fiber_) {
    if (g_current_fiber == this) {
      g_current_fiber = nullptr;
    }
  } else {
    assert(this != g_current_fiber &&
           "Destroy called on the currently running fiber");
  }
  delete this;
}

}  // namespace rex::platform

#endif  // REX_PLATFORM_ANDROID && __aarch64__
