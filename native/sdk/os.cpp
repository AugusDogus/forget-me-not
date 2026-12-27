#ifdef __APPLE__
// Darwin exposes the cooperative context API only in X/Open mode.
#define _XOPEN_SOURCE 700
#define _DARWIN_C_SOURCE
#endif

#include "sdk/os.h"
#include "paths.h"
#include "sdk/atomic_file.h"
#include "sdk/vi.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <list>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#elif defined(__ANDROID__)
#include "android/context.h"
#else
#include <ucontext.h>
#endif

#if __has_feature(address_sanitizer) && !defined(_WIN32)
#define AWL_ASAN_CONTEXT 1
#include <sanitizer/common_interface_defs.h>
#endif

namespace {

// Keep guest handles and queue buffers at their original sizes. Only one
// host thread runs game code, even when DVD callbacks resume other threads.
enum class Wait { None, Retrace, Message, Space, Ended };

struct Thread {
    OSThread* handle{};
    OSThreadEntry entry{};
    void* argument{};
    s32 priority{16}, suspended{};
    bool interrupts{true};
    Wait wait{};
    void* queue{};
#ifdef _WIN32
    void* fiber{};
    ~Thread() {
        // The primary fiber belongs to the main thread.
        if (entry && fiber) DeleteFiber(fiber);
    }
#else
#ifdef __ANDROID__
    awl::android::Context context{};
#else
    ucontext_t context{};
#endif
    std::unique_ptr<std::byte[]> stack;
#ifdef AWL_ASAN_CONTEXT
    void* fakeStack{};
#endif
#endif
};

struct Queue {
    std::deque<void*> messages;
    std::size_t capacity;
};

struct Scheduler {
    OSThread main{};
    std::list<Thread> threads{1};
    Thread* current{&threads.front()};
    std::unordered_map<void*, Queue> queues;
    std::vector<OSAlarm*> alarms;
    OSTime now{}, nextRetrace{awl::os::ticksPerRetrace};
    bool inCallback{};
#ifdef AWL_ASAN_CONTEXT
    Thread* previous{};
#endif

    Scheduler() {
        current->handle = &main;
#ifdef _WIN32
        current->fiber = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiberEx(nullptr, FIBER_FLAG_FLOAT_SWITCH);
        if (!current->fiber) {
            std::fprintf(stderr, "Cannot initialize the game scheduler. ConvertThreadToFiberEx error %lu.\n",
                         GetLastError());
            std::abort();
        }
#endif
    }
};

Scheduler& scheduler() {
    static Scheduler instance;
    return instance;
}

[[noreturn]] void fail(const char* message, const void* object) {
    std::fprintf(stderr, "OS at tick %lld, object %p: %s\n", scheduler().now, object, message);
    std::abort();
}

Thread* find(OSThread* handle) {
    for (auto& thread : scheduler().threads) {
        if (thread.handle == handle) return &thread;
    }
    return nullptr;
}

Thread* ready(Thread* skip = nullptr) {
    Thread* best = nullptr;
    for (auto& thread : scheduler().threads) {
        if (&thread == skip || thread.wait != Wait::None || thread.suspended) continue;
        if (!best || thread.priority < best->priority) best = &thread;
    }
    return best;
}

void wake(Wait wait, void* queue = nullptr) {
    for (auto& thread : scheduler().threads) {
        if (thread.wait == wait && thread.queue == queue) {
            thread.wait = Wait::None;
            thread.queue = nullptr;
        }
    }
}

void arrive() {
    auto& s = scheduler();
#ifdef AWL_ASAN_CONTEXT
    const void* low{};
    std::size_t size{};
    __sanitizer_finish_switch_fiber(s.current->fakeStack, &low, &size);
    if (s.previous->handle == &s.main) {
        s.previous->context.uc_stack.ss_sp = const_cast<void*>(low);
        s.previous->context.uc_stack.ss_size = size;
    }
#endif
    // A thread cannot release its own stack until the switch is complete.
    s.threads.remove_if([](const Thread& thread) { return thread.wait == Wait::Ended; });
}

void switchTo(Thread* next) {
    auto& s = scheduler();
    if (s.current == next) return;
    // Keep next off the sanitizer fake stack. Leaving an ended fiber
    // releases that stack before swapcontext reads the destination.
    auto* from = s.current;
    s.current = next;
#ifdef AWL_ASAN_CONTEXT
    s.previous = from;
    __sanitizer_start_switch_fiber(from->wait == Wait::Ended ? nullptr : &from->fakeStack,
                                  next->context.uc_stack.ss_sp, next->context.uc_stack.ss_size);
#endif
#ifdef _WIN32
    SwitchToFiber(next->fiber);
#elif defined(__ANDROID__)
    from->context.switchTo(next->context);
#else
    if (swapcontext(&from->context, &next->context) < 0) fail("swapcontext failed", next->handle);
#endif
    arrive();
}

void reschedule() {
    auto& s = scheduler();
    if (s.inCallback || !s.current->interrupts) return;
    auto* next = ready();
    if (next && next->priority < s.current->priority) switchTo(next);
}

OSTime nextEvent() {
    auto& s = scheduler();
    return s.alarms.empty() ? s.nextRetrace : std::min(s.nextRetrace, s.alarms.front()->fire);
}

void dispatch() {
    auto& s = scheduler();
    if (s.inCallback || nextEvent() > s.now) return;
    s.inCallback = true;
    const bool enabled = std::exchange(s.current->interrupts, false);
    while (nextEvent() <= s.now) {
        if (nextEvent() == s.nextRetrace) {
            s.nextRetrace += awl::os::ticksPerRetrace;
            awl::vi::retrace();
            wake(Wait::Retrace);
        } else {
            auto* alarm = s.alarms.front();
            s.alarms.erase(s.alarms.begin());
            auto handler = std::exchange(alarm->handler, nullptr);
            handler(alarm, nullptr);
        }
    }
    s.current->interrupts = enabled;
    s.inCallback = false;
}

// When all threads sleep, advance straight to the first possible wakeup.
// DecodeQueue sleeps with interrupts masked on the suspended thread.
void block(Wait wait, void* queue = nullptr) {
    auto& s = scheduler();
    if (s.inCallback) fail("A callback attempted to block", queue);
    s.current->wait = wait;
    s.current->queue = queue;
    while (!ready()) {
        s.now = std::max(s.now, nextEvent());
        dispatch();
    }
    switchTo(ready());
}

void beginThread() {
    arrive();
    auto* self = scheduler().current;
    self->entry(self->argument);
    block(Wait::Ended);
    fail("An ended thread resumed", self->handle);
}

Queue& queueFor(void* handle) {
    auto& queues = scheduler().queues;
    auto found = queues.find(handle);
    if (found == queues.end()) fail("Message queue used before OSInitMessageQueue", handle);
    return found->second;
}

BOOL setInterrupts(bool enabled) {
    const bool previous = std::exchange(scheduler().current->interrupts, enabled);
    if (enabled) {
        dispatch();
        reschedule();
    }
    return previous;
}

// GameCube sound mode lives in console SRAM, shared by both diary entries.
constexpr std::string_view monoMode = "mono\n", stereoMode = "stereo\n";
struct SoundMode {
    bool stereo = true;
    std::filesystem::path path;
    std::optional<awl::FileStamp> previous;
};
SoundMode sound;

} // namespace

namespace awl::os {

void loadSoundMode(const std::filesystem::path& directory) {
    sound = {};
    if (directory.empty()) return;
    const auto path = std::filesystem::absolute(directory) / soundModeFilename;
    FileStamp stamp{};
    char buffer[stereoMode.size()];
    const auto result = readGameFile(path, std::as_writable_bytes(std::span(buffer)), stamp);
    if (result == FileRead::Missing) {
        sound.path = path;
        return;
    }
    if (result == FileRead::Loaded) {
        const std::string_view mode(buffer, stamp.size);
        if (mode == monoMode || mode == stereoMode) {
            sound = {mode == stereoMode, path, stamp};
            return;
        }
    }
    std::fprintf(stderr, "Cannot read sound mode from %s. The file was preserved. "
                         "Using stereo for this session. Check the file or choose another --card directory.\n",
                 utf8(path).c_str());
}

OSTime now() { return scheduler().now; }

void poll() {
    auto& s = scheduler();
    if (s.inCallback) return;
    // A small deterministic step lets busy waits progress without charging
    // each clock read an entire video field.
    s.now += 5000;
    if (s.current->interrupts) {
        dispatch();
        reschedule();
    }
}

void waitForRetrace() { block(Wait::Retrace); }

} // namespace awl::os

extern "C" {

u32 __OSBusClock = 162000000;

void AWLHostPoll() {
    awl::os::poll();
    auto& s = scheduler();
    if (s.inCallback || !s.current->interrupts) return;
    // LoadQueue also spins on lower-priority decoder work.
    if (auto* other = ready(s.current)) switchTo(other);
}

OSTime OSGetTime() {
    awl::os::poll();
    return awl::os::now();
}

unsigned long OSGetTick() { return static_cast<u32>(OSGetTime()); }

BOOL OSDisableInterrupts() { return setInterrupts(false); }
BOOL OSEnableInterrupts() { return setInterrupts(true); }
BOOL OSRestoreInterrupts(BOOL enabled) { return setInterrupts(enabled != 0); }

void OSCreateAlarm(OSAlarm* alarm) { *alarm = {}; }

void OSSetAlarm(OSAlarm* alarm, OSTime ticks, OSAlarmHandler handler) {
    auto& s = scheduler();
    std::erase(s.alarms, alarm);
    alarm->handler = handler;
    alarm->fire = s.now + std::max<OSTime>(0, ticks);
    auto pos = std::upper_bound(s.alarms.begin(), s.alarms.end(), alarm->fire,
                                [](OSTime fire, const OSAlarm* item) { return fire < item->fire; });
    s.alarms.insert(pos, alarm);
}

OSThread* OSGetCurrentThread() { return scheduler().current->handle; }

BOOL OSCreateThread(OSThread* handle, OSThreadEntry entry, void* arg, void*, u32,
                    s32 priority, u16) {
    if (!handle || !entry || priority < 0 || priority > 31 || find(handle)) return FALSE;
    auto& thread = scheduler().threads.emplace_back();
    thread.handle = handle;
    thread.entry = entry;
    thread.argument = arg;
    thread.priority = priority;
    thread.suspended = 1;
    // The game's 4 KiB PPC stacks cannot hold native library calls.
    constexpr std::size_t stackSize = 256 * 1024;
#ifdef _WIN32
    thread.fiber = CreateFiberEx(0, stackSize, FIBER_FLAG_FLOAT_SWITCH, [](void*) { beginThread(); }, nullptr);
    if (!thread.fiber) {
        scheduler().threads.pop_back();
        return FALSE;
    }
#else
    thread.stack = std::make_unique_for_overwrite<std::byte[]>(stackSize);
#ifdef __ANDROID__
    if (!thread.context.initialize<beginThread>(thread.stack.get(), stackSize))
        fail("Cannot initialize Android thread stack", handle);
#else
    if (getcontext(&thread.context) < 0) fail("getcontext failed", handle);
    thread.context.uc_stack.ss_sp = thread.stack.get();
    thread.context.uc_stack.ss_size = stackSize;
    thread.context.uc_link = nullptr;
    makecontext(&thread.context, beginThread, 0);
#endif
#endif
    return TRUE;
}

s32 OSResumeThread(OSThread* handle) {
    auto* thread = find(handle);
    if (!thread || !thread->suspended) return 0;
    const auto before = thread->suspended--;
    reschedule();
    return before;
}

s32 OSSuspendThread(OSThread* handle) {
    auto* thread = find(handle);
    if (!thread) return 0;
    const auto before = thread->suspended++;
    if (thread == scheduler().current) block(Wait::None);
    return before;
}

void OSCancelThread(OSThread* handle) {
    auto& s = scheduler();
    if (s.current->handle == handle) block(Wait::Ended);
    s.threads.remove_if([handle](const Thread& thread) { return thread.handle == handle; });
}

BOOL OSIsThreadTerminated(OSThread* handle) {
    AWLHostPoll();
    return !find(handle);
}

void OSInitMessageQueue(void* handle, void*, s32 count) {
    if (count <= 0) fail("OSInitMessageQueue requires positive capacity", handle);
    scheduler().queues[handle] = {{}, static_cast<std::size_t>(count)};
}

BOOL OSSendMessage(void* handle, void* message, s32 flags) {
    auto& queue = queueFor(handle);
    while (queue.messages.size() == queue.capacity) {
        if (!(flags & 1)) return FALSE;
        block(Wait::Space, handle);
    }
    queue.messages.push_back(message);
    wake(Wait::Message, handle);
    reschedule();
    return TRUE;
}

BOOL OSReceiveMessage(void* handle, void** message, s32 flags) {
    auto& queue = queueFor(handle);
    while (queue.messages.empty()) {
        if (!(flags & 1)) return FALSE;
        block(Wait::Message, handle);
    }
    if (message) *message = queue.messages.front();
    queue.messages.pop_front();
    wake(Wait::Space, handle);
    reschedule();
    return TRUE;
}

void OSReport(const char* format, ...) {
    std::va_list args;
    va_start(args, format);
    std::vfprintf(stderr, format, args);
    va_end(args);
}

BOOL OSGetResetButtonState() { return FALSE; }
void OSResetSystem(int reset, u32 code, BOOL menu) {
    OSReport("Console reset requested (reset=%d code=%u menu=%d). Exiting.\n", reset, code, menu);
    std::fflush(nullptr);
    std::_Exit(0);
}

s32 OSGetSoundMode() { return sound.stereo; }
void OSSetSoundMode(s32 mode) {
    if (sound.stereo == (mode != 0)) return;
    sound.stereo = mode != 0;
    if (sound.path.empty()) return;
    const auto text = sound.stereo ? stereoMode : monoMode;
    if (!awl::commitGameFile(sound.path, std::as_bytes(std::span(text)), sound.previous)) {
        std::fprintf(stderr, "Could not save sound mode to %s. The change only applies to this session. "
                             "Check directory permissions or close other running copies of the game.\n",
                     awl::utf8(sound.path).c_str());
    }
}

// The native linker resolves module names. There is no PPC stack chain
// for the optional _unresolved diagnostic to walk.
void OSSetStringTable(void*) {}
void* OSGetStackPointer() { return nullptr; }

// CPU and the headless graphics backend already share coherent memory.
void DCFlushRange(void*, u32) {}
void DCStoreRange(void*, u32) {}
void DCInvalidateRange(void*, u32) {}
void LCEnable() {}
void LCDisable() {}

} // extern "C"
