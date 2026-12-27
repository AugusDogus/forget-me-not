#include <cassert>
#include <string>
#include "game/List.inl"
#include "game/ScreenEffect.h"

template struct ListNode<ScheduledTask>;
template struct ListNode<DrawTask>;
template struct ListNode<UpdateTask>;
template struct IntrusiveList<ScheduledTask>;
template struct IntrusiveList<DrawTask>;
template struct IntrusiveList<UpdateTask>;

static std::string calls;
static u32 milliseconds;

u32 GetFrameTime() {
    return milliseconds;
}

static GXColor lastColor;
static int drawCount;

extern "C" void GXSetChanMatColor(GXChannelID channel, GXColor color) {
    assert(channel == GX_COLOR0A0);
    lastColor = color;
    ++drawCount;
}

void checkEffects(TaskManager& tasks);

struct Probe : Task {
    explicit Probe(char id) : id(id), remove(false) {}

    s32 BeginUpdate(u32 events) {
        assert(events == 0xA5);
        calls += id;
        if (remove) {
            ScheduledTask::Unlink();
        }
        return 1;
    }

    s32 Tick(u32 events) {
        assert(events == 0x12);
        calls += id;
        calls += 't';
        return 0;
    }

    s32 EndUpdate(u32 events) {
        assert(events == 0x34);
        calls += id;
        calls += 'e';
        return 0;
    }

    s32 Draw(u32 events) {
        assert(events == 0x56);
        calls += id;
        calls += 'd';
        return 0;
    }

    s32 LateUpdate(u32 events) {
        assert(events == 0x78);
        calls += id;
        calls += 'l';
        return 0;
    }

    char id;
    bool remove;
};

static void checkQueues(TaskManager& tasks) {
    Probe a('a'), b('b'), c('c'), d('d');
    assert(a.ScheduledTask::value == static_cast<ScheduledTask*>(&a));
    assert(a.DrawTask::value == static_cast<DrawTask*>(&a));
    assert(a.UpdateTask::value == static_cast<UpdateTask*>(&a));
    tasks.Register(&a, 0x3010);
    tasks.Register(&b, 0x2010);
    tasks.Register(&c, 0x2010);
    tasks.Register(&d, 0x1000);
    tasks.DrawQueue::Register(&b, 2);
    tasks.DrawQueue::Register(&a, 1);
    tasks.UpdateQueue::Register(&b, 3);
    tasks.UpdateQueue::Register(&a, 4);

    // Equal priorities run newest first. Skipping a group only affects scheduled work.
    tasks.Block(0x3FFF);
    assert(tasks.Scheduler::IsBlocked(0x3000));
    assert(!tasks.Scheduler::IsBlocked(0x4000));
    c.remove = true;
    tasks.BeginUpdate(0xA5);
    assert(calls == "dcb");
    assert(!c.ScheduledTask::owner);
    tasks.Update(0x12);
    tasks.blocked.Clear();
    tasks.EndUpdate(0x34);
    assert(calls == "dcbdtbtdebeae");
    tasks.UpdateQueue::Update(0x78);
    tasks.UpdateQueue::Clear();
    tasks.DrawQueue::Draw(0x56);
    tasks.DrawQueue::Clear();
    assert(calls == "dcbdtbtdebeaeblaladbd");
    assert(!a.DrawTask::owner && !a.UpdateTask::owner);
    assert(a.ScheduledTask::owner && b.ScheduledTask::owner);
    {
        Probe e('e');
        tasks.Register(&e, 0);
        tasks.DrawQueue::Register(&e, 0);
        tasks.UpdateQueue::Register(&e, 0);
    }
    assert(tasks.DrawQueue::head.next == &tasks.DrawQueue::tail);
    assert(tasks.UpdateQueue::head.next == &tasks.UpdateQueue::tail);
    calls.clear();
    tasks.BeginUpdate(0xA5);
    assert(calls == "dba");
}

static void runFade(TaskManager& tasks, u32 now) {
    milliseconds = now;
    tasks.BeginUpdate(0);
    tasks.DrawQueue::Draw(0);
    tasks.DrawQueue::Clear();
}

static void checkFade(TaskManager& tasks) {
    ScreenFade fade;
    const GXColor dark = {0, 12, 255, 0};
    const GXColor light = {255, 80, 0, 255};
    milliseconds = 100;
    fade.Start(dark, light, 1.0f, false, false);
    assert(fade.IsFading() && fade.drawPriority == 0xCFFE);
    runFade(tasks, 600);
    assert(drawCount == 1 && lastColor.r == 127 && lastColor.g == 46);
    assert(lastColor.b == 127 && lastColor.a == 127);
    runFade(tasks, 1100);
    assert(drawCount == 2 && lastColor.a == 255 && fade.IsFading());
    runFade(tasks, 1101);
    assert(drawCount == 3 && lastColor.a == 255 && !fade.IsFading());
    assert(!fade.ScheduledTask::owner);
    runFade(tasks, 1102);
    assert(drawCount == 3);

    // Zero duration finishes immediately. A held color keeps drawing until replaced.
    fade.Start(dark, 0.0f, true, true);
    runFade(tasks, 1102);
    assert(fade.phase == ScreenFade::Holding && fade.drawPriority == 0xDFFF);
    assert(drawCount == 4 && lastColor.a == 0);
    runFade(tasks, 1120);
    assert(drawCount == 5 && fade.ScheduledTask::owner);
    milliseconds = 0xFFFFFF00;
    fade.Start(light, 1.0f, false, false);
    runFade(tasks, 244);
    assert(drawCount == 6 && lastColor.a == 127 && fade.IsFading());
}

int main() {
    assert(!gTasks);
    Probe survivor('s');
    {
        TaskManager tasks;
        assert(gTasks == &tasks);
        checkQueues(tasks);
        assert(tasks.Scheduler::head.next == &tasks.Scheduler::tail);
        checkFade(tasks);
        checkEffects(tasks);
        assert(!gScreenEffects);
        assert(tasks.Scheduler::head.next == &tasks.Scheduler::tail);
        tasks.Register(&survivor, 1);
        tasks.DrawQueue::Register(&survivor, 1);
        tasks.UpdateQueue::Register(&survivor, 1);
    }
    assert(!gTasks);
    assert(!survivor.ScheduledTask::owner && !survivor.DrawTask::owner && !survivor.UpdateTask::owner);
}
