#pragma once

#include <cstddef>
#include <signal.h>

#define MINICORO_IMPL
#define MCO_API static
#define MCO_NO_MULTITHREAD
#define MCO_NO_DEFAULT_ALLOCATOR
#define MCO_NO_DEBUG
#include <minicoro.h>

namespace awl::android {

// The scheduler can resume any ready thread, including one other than the
// caller. Use minicoro's stack switch directly, without its parent chain.
struct Context {
    stack_t uc_stack{}; // Also used by the scheduler's sanitizer callbacks.
    _mco_ctxbuf registers{};
    mco_coro start{};

    template<void (*entry)()>
    bool initialize(void* stack, std::size_t size) {
        uc_stack.ss_sp = stack;
        uc_stack.ss_size = size;
        start.func = [](mco_coro*) { entry(); };
        return _mco_makectx(&start, &registers, stack, size) == MCO_SUCCESS;
    }

    void switchTo(Context& next) {
        _mco_switch(&registers, &next.registers);
    }
};

} // namespace awl::android
