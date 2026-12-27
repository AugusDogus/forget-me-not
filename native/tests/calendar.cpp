#include "disc.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MessagePlayer.h"
#include "game/Preload.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/os.h"
#include "wlp1/Calendar.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

void InitializeGame();
extern "C" {
void InitializeCalendarAgc();
u32 CountMessageBytes(const u8*);
extern Agc calendarGraphics;
extern ConversationWindow* gDialogTask;
extern awl::PadState padCopyStatus[4];
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void step(u32 pressed = 0, u32 repeat = 0) {
    padCopyStatus[0].pressed = pressed;
    padCopyStatus[0].repeat = repeat;
    gTasks->BeginUpdate(0);
    gTasks->UpdateQueue::Update(0);
    gTasks->UpdateQueue::Clear();
    gScreen->BeginFrame();
    gTasks->DrawQueue::Draw(0);
    gTasks->DrawQueue::Clear();
    awl::os::waitForRetrace();
    AdvanceFrame();
}

bool sameMessage(const u8* left, const u8* right) {
    if (!left || !right) return false;
    const u32 bytes = CountMessageBytes(left);
    return bytes == CountMessageBytes(right) && !std::memcmp(left, right, bytes);
}

void checkCalendar(u32 chapter, u32 season, u32 today) {
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    gClock->Set(chapter, 0, season, today, 5, 0, 0);
    LoadCalendarGraphics(season);
    {
        CalendarScreen calendar;
        CalendarResult result{};
        check(!GetCalendarResult(&calendar, &result), "Calendar reported completion before opening");
        gTasks->Register(&calendar, 0xe001);
        for (int i = 0; i < 40 && calendar.phase != 3; ++i) step();
        check(calendar.phase == 3 && static_cast<u32>(calendar.day) == today,
              "Calendar did not open on the current day");
        const auto before = awl::gx::stats();
        step();
        const auto after = awl::gx::stats();
        const bool hasHoliday = (chapter != 0 && season == 0) || season == 2;
        const auto images = hasHoliday ? 6u : 5u;
        check(after.draws >= before.draws + images && after.unsupported == before.unsupported,
              "Calendar did not draw the background, cursor, current day and events");
        check(calendar.today.position.x == calendar.cursor.position.x &&
              calendar.today.position.y == calendar.cursor.position.y, "Cursor missed today's marker");
        const auto* noPlans = GetMessageText(gMessageBank, 0x29, 0xC4);
        for (int i = 0; i < 10; ++i) {
            const auto& cell = calendar.days[i];
            const bool holiday = (chapter != 0 && season == 0 && i == 0) || (season == 2 && i == 4);
            const bool market = i == 2 || i == 7;
            check(cell.flags == (market ? 4u : holiday ? 8u : 0u), "Wrong calendar event for date");
            check((cell.market.icon == &calendarGraphics) == market &&
                  (cell.holiday.icon == &calendarGraphics) == holiday, "Wrong calendar marker");
            check(cell.text.data && cell.text.data[0], "Calendar date has no description");
            check(sameMessage(cell.text.data, noPlans) == (cell.flags == 0),
                  "Calendar used the ordinary day message on the wrong date");
        }
        if (chapter == 0 && season == 0) {
            const auto move = [&](u32 direction, s32 expected) {
                step(0, direction);
                check(calendar.day == expected, "Calendar cursor moved to the wrong day");
            };
            move(awl::PadLeft, 9);
            move(awl::PadStickRight, 0);
            move(awl::PadUp, 8);
            move(awl::PadStickDown, 0);
            move(awl::PadRight, 1);
            move(awl::PadDown, 5);
            move(awl::PadDown, 9);
            move(awl::PadDown, 1);
            move(awl::PadRight, 2);
            move(awl::PadUp, 6);
            move(awl::PadDown, 2);
            check(calendar.cursor.position.x == -164 && calendar.cursor.position.y == -20,
                  "Cursor did not reach Spring 3");
            step(awl::PadA);
            step();
            check(calendar.day == 2 && calendar.current == 1 && calendar.request.message == 2 &&
                  gDialogTask->dialog.status != DialogContents::Idle, "Market details did not open");
            check(sameMessage(gDialogTask->dialog.playback.start, calendar.days[2].text.data),
                  "Market details did not show the selected day's message");
            step(0, awl::PadRight);
            check(calendar.day == 2, "Cursor moved while the message was open");
            for (int i = 0; i < 150 && calendar.current != -1; ++i) step(i % 20 == 19 ? awl::PadA : 0);
            check(calendar.current == -1 && !calendar.closed, "Dismissing details closed the calendar");
        }
        step(season ? awl::PadStart : awl::PadB);
        for (int i = 0; i < 40 && !calendar.closed; ++i) step();
        check(GetCalendarResult(&calendar, &result) && result.next == 32 && result.arguments[0] == calendar.day,
              "Calendar did not return the selected day");
    }
    ReleaseCalendarGraphics();
    check(low == lowArenaAllocationCount && high == highArenaAllocationCount,
          "Closed calendar retained allocations");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    FileUpdater updater;
    PreloadManager preloads;
    SelectFileUpdate(gFileUpdater, 0);
    updater.Start();
    for (int i = 0; i < 10000 && !IsFileUpdateDone(&updater); ++i) {
        gTasks->BeginUpdate(0);
        gTasks->DrawQueue::Clear();
        awl::os::waitForRetrace();
        AdvanceFrame();
    }
    check(IsFileUpdateDone(&updater), "Common files did not finish loading");
    updater.Finish();
    ScreenProjection projection;
    gTasks->Register(&projection, 0xe000);
    SaveGame save;
    SceneController scenes;
    scenes.currentScene = 33;
    scenes.lastScene = 6;
    scenes.Enter(33);
    InitializeCalendarAgc();
    checkCalendar(0, 0, 0);
    checkCalendar(1, 0, 9);
    checkCalendar(0, 1, 3);
    checkCalendar(0, 2, 4);
    checkCalendar(0, 3, 8);
} catch (const std::exception& error) {
    std::cerr << "Calendar test failed. " << error.what() << '\n';
    return 1;
}
