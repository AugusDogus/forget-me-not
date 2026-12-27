#include "dolphin/vi.h"
#include "sdk/gba.h"
#include "sdk/os.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace {

void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
}

struct Job {
    OSThread thread{};
    int queue{}, value{};
};

void* receiver(void* arg) {
    auto& job = *static_cast<Job*>(arg);
    check(OSGetCurrentThread() == &job.thread, "Thread handle changed on first dispatch");
    ++job.value;
    void* message{};
    check(OSReceiveMessage(&job.queue, &message, 1) && message == &job, "Lost blocking receive");
    ++job.value;
    return nullptr;
}

void messages() {
    Job job;
    OSInitMessageQueue(&job.queue, nullptr, 1);
    check(!OSReceiveMessage(&job.queue, nullptr, 0), "Empty receive succeeded");
    check(OSCreateThread(&job.thread, receiver, &job, nullptr, 4096, 4, 1), "Thread creation failed");
    check(OSSuspendThread(&job.thread) == 1 && OSResumeThread(&job.thread) == 2 && !job.value,
          "Suspension depth was lost");
    check(OSResumeThread(&job.thread) == 1 && job.value == 1, "High priority worker failed to run");
    check(OSSendMessage(&job.queue, &job, 1) && job.value == 2, "Message failed to wake receiver");
    check(OSIsThreadTerminated(&job.thread), "Returned worker stayed runnable");

    check(OSCreateThread(&job.thread, receiver, &job, nullptr, 4096, 31, 1), "Thread reuse failed");
    OSResumeThread(&job.thread);
    check(job.value == 2, "Low priority thread preempted the main thread");
    check(OSSendMessage(&job.queue, &job, 0) && !OSSendMessage(&job.queue, &job, 0),
          "Queue capacity was ignored");
    check(OSSendMessage(&job.queue, nullptr, 1) && job.value == 3,
          "Low priority receiver did not yield after waking the sender");
    AWLHostPoll();
    check(job.value == 4, "Polling did not resume the decoder");
    check(OSReceiveMessage(&job.queue, nullptr, 0), "Null message was lost");
}

struct SleepAlarm : OSAlarm { OSThread* thread; };

void wake(OSAlarm* alarm, OSContext*) {
    check(!OSDisableInterrupts(), "Interrupts were enabled in alarm callback");
    OSResumeThread(static_cast<SleepAlarm*>(alarm)->thread);
}

void alarm() {
    SleepAlarm alarm;
    OSCreateAlarm(&alarm);
    alarm.thread = OSGetCurrentThread();
    const auto enabled = OSDisableInterrupts();
    check(enabled && !OSDisableInterrupts(), "Interrupt nesting is inconsistent");
    const auto start = OSGetTime();
    OSSetAlarm(&alarm, 648000, wake);
    OSSuspendThread(alarm.thread);
    check(!OSRestoreInterrupts(enabled), "Alarm disturbed caller interrupt state");
    check(OSGetTime() - start >= 648000 && !alarm.handler, "Sleep alarm fired too early");
}

void stopwatch() {
    unsigned char bytes[0x31];
    auto* watch = bytes + 1;
    OSInitStopwatch(watch, "test");
    check(!OSCheckStopwatch(watch), "New stopwatch already has time");
    OSStartStopwatch(watch);
    VIWaitForRetrace();
    VIWaitForRetrace();
    OSStopStopwatch(watch);
    const auto elapsed = OSCheckStopwatch(watch);
    check(elapsed >= awl::os::ticksPerRetrace, "Stopwatch missed a retrace");
    VIWaitForRetrace();
    check(OSCheckStopwatch(watch) == elapsed, "Stopped watch kept running");
    OSResetStopwatch(watch);
    check(!OSCheckStopwatch(watch), "Reset kept elapsed time");
}

void disconnectedLink() {
    GBAInit();
    u8 status = 0xff;
    u8 packet[] = {1, 2, 3, 4};
    check(GBAReset(1, &status) == 1 && GBAGetStatus(1, &status) == 1 &&
          GBARead(1, packet, &status) == 1 && GBAWrite(1, packet, &status) == 1,
          "Missing GBA was reported as connected");
    check(status == 0xff && packet[0] == 1 && packet[3] == 4, "Failed link modified output");
}

void soundMode() {
    char directory[] = "/tmp/awl-sound-XXXXXX";
    check(mkdtemp(directory), "Could not create a private sound mode directory");
    const auto path = std::filesystem::path(directory) / awl::os::soundModeFilename;
    awl::os::loadSoundMode(directory);
    check(OSGetSoundMode() == 1, "Fresh settings did not default to stereo");
    OSSetSoundMode(1);
    check(!std::filesystem::exists(path), "Startup wrote an unchanged sound mode");
    OSSetSoundMode(0);
    awl::os::loadSoundMode({});
    check(OSGetSoundMode() == 1, "Sound mode leaked into a session without a card");
    awl::os::loadSoundMode(directory);
    check(OSGetSoundMode() == 0, "Mono setting was lost");
    OSSetSoundMode(1);
    awl::os::loadSoundMode(directory);
    check(OSGetSoundMode() == 1, "Could not switch back to stereo");
    std::ofstream(path) << "unrelated";
    awl::os::loadSoundMode(directory);
    OSSetSoundMode(0);
    std::string stored;
    std::ifstream(path) >> stored;
    check(OSGetSoundMode() == 0 && stored == "unrelated",
          "Invalid preferences blocked the session change or were overwritten");
    std::filesystem::remove_all(directory);
}

} // namespace

int main() {
    messages();
    alarm();
    stopwatch();
    disconnectedLink();
    soundMode();
}
