#include "disc.h"
#include "game/Camera.h"
#include "game/DvdErrorScreen.h"
#include "game/FileManager.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/Memory.h"
#include "game/MessagePlayer.h"
#include "game/Preload.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/TextBuffer.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/os.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

extern "C" {
void InitializeGameGraphics();
extern ConversationWindow* gDialogTask;
extern void* gMessageBank;
extern awl::PadState padCopyStatus[4];
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
const u8* GetMessageText(void*, u8, u32);
u32 CountMessageBytes(const u8*);
u8* GetTextBufferData(const TextBuffer*);
const u8* GetConstTextBufferData(const TextBuffer*);
void ReserveTextBuffer(TextBuffer*, u32);
TemporaryTextBuffer* AssignTemporaryTextMessage(TemporaryTextBuffer*, const u8*);
void UpdateChoiceMenu(ChoiceWindow*);
void DrawChoiceMenu(ChoiceWindow*);
bool TryOpenDialogueWindow(ConversationWindow*, s32, s32, u32, s32, s32, u8, MessageCallback);
void ResetChoiceMenu(ChoiceWindow*);
void ShowMenuFrame(MenuFrame*);
void HideMenuFrame(MenuFrame*);
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void loadCommonFiles() {
    SelectFileUpdate(gFileUpdater, 0);
    gFileUpdater->Start();
    for (int i = 0; i < 10000 && !IsFileUpdateDone(gFileUpdater); ++i) {
        gTasks->BeginUpdate(0);
        gTasks->DrawQueue::Clear();
        awl::os::waitForRetrace();
        AdvanceFrame();
    }
    check(IsFileUpdateDone(gFileUpdater), "Common files did not finish loading");
    gFileUpdater->Finish();
    check(gDialogTask && gDialogTask->dialog.status == DialogContents::Idle && gMessageBank,
          "Common files loaded without an idle dialog and message bank");
}

void checkTextBuffers(const u8* options, u32 length) {
    const auto low = lowArenaAllocationCount;
    const auto high = highArenaAllocationCount;
    {
        TextBuffer text;
        ReserveTextBuffer(&text, 17);
        auto* data = GetTextBufferData(&text);
        check(data && data == GetConstTextBufferData(&text) && text.capacity == 32 &&
                  lowArenaAllocationCount == low + 1, "Text buffer did not allocate a low arena block");
        *data = 1;
        ReserveTextBuffer(&text, 25);
        check(GetTextBufferData(&text) == data && !*data, "Text buffer failed to reuse its capacity");
        TemporaryTextBuffer temp;
        check(AssignTemporaryTextMessage(&temp, options) == &temp && temp.data &&
                  !std::memcmp(temp.data, options, length), "Temporary message copy changed");
        ReserveTextBuffer(&temp, temp.capacity + 1);
        check(highArenaAllocationCount == high + 1, "Temporary message growth leaked a high arena block");
    }
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Text buffers leaked game memory");
}

void checkChoice(ChoiceWindow& menu, const u8* options, u32 length, ChoiceWindow::Mode mode) {
    const auto low = lowArenaAllocationCount;
    const bool cancel = mode == ChoiceWindow::Alternate;
    const u8* end = nullptr;
    check(menu.IsIdle() && TryOpenChoiceMenu(&menu, mode, 2, options, 0, cancel, &end, 10, 20),
          "Could not open a binary choice");
    check(!TryOpenChoiceMenu(&menu, mode, 2, options, 0, cancel, nullptr, 10, 20),
          "An active choice was replaced");
    check(menu.panel && menu.panel->state == MenuFrame::Opening && menu.panel->width == 120 &&
              menu.panel->height == 64 && end == options + length - 1 && menu.text.data &&
              !std::memcmp(menu.text.data, options, length), "Choice dimensions or copied text changed");

    const auto before = awl::gx::stats().draws;
    HideMenuFrame(menu.panel);
    DrawChoiceMenu(&menu);
    check(awl::gx::stats().draws == before, "A hidden choice frame still drew");
    ShowMenuFrame(menu.panel);
    DrawChoiceMenu(&menu);
    check(awl::gx::stats().draws == before + 9, "The choice frame did not draw all nine tiles");
    UpdateChoiceMenu(&menu);
    DrawChoiceMenu(&menu);
    check(menu.panel->state == MenuFrame::Open && awl::gx::stats().draws > before + 18 &&
              menu.cursor.group.position.x == 46 && menu.cursor.group.position.y == 32,
          "The active choice did not render its text and cursor");

    auto& pad = padCopyStatus[0];
    pad.repeat = awl::PadStickUp;
    UpdateChoiceMenu(&menu);
    check(menu.selected == 1, "Up did not wrap to the last choice");
    pad.repeat = awl::PadStickDown;
    UpdateChoiceMenu(&menu);
    check(menu.selected == 0, "Down did not wrap to the first choice");
    UpdateChoiceMenu(&menu);
    pad.repeat = 0;
    pad.pressed = awl::PadB;
    UpdateChoiceMenu(&menu);
    if (!cancel) {
        check(menu.panel->state == MenuFrame::Open, "B closed a choice with cancellation disabled");
        pad.pressed = awl::PadA;
        UpdateChoiceMenu(&menu);
    }
    pad.pressed = 0;
    check(menu.panel->state == MenuFrame::Closing && menu.result == (cancel ? -1 : 1),
          "Incorrect result after confirming or cancelling the choice");
    DrawChoiceMenu(&menu);
    UpdateChoiceMenu(&menu);
    check(menu.IsIdle() && menu.panel->state == MenuFrame::Closed && !menu.text.data &&
              !menu.text.capacity && lowArenaAllocationCount == low, "Closing the choice retained its text");
    ResetChoiceMenu(&menu);
    check(menu.IsIdle() && !menu.panel && menu.result == -1, "Reset left a stale choice result");
}

void stepDialog(u32 pressed = 0, u32 repeat = 0) {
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

void checkCardWarning() {
    Camera camera;
    ScreenProjection projection;
    gTasks->Register(&projection, 0xe000);
    const auto low = lowArenaAllocationCount;
    const auto high = highArenaAllocationCount;
    auto& dialog = gDialogTask->dialog;
    auto& menu = dialog.playback.menu;
    auto open = [] { return TryOpenDialogueWindow(gDialogTask, 2, 0x29, 0x90, -1, 112, 0, nullptr); };
    check(open() && !open(), "The missing memory card warning did not open exclusively");
    for (int i = 0; i < 12; ++i) stepDialog();
    check(dialog.status == DialogContents::Playing && menu.IsIdle(), "The warning skipped the message");
    stepDialog(awl::PadA);
    for (int i = 0; i < 30 && (!menu.panel || menu.panel->state != MenuFrame::Open); ++i) stepDialog();
    check(menu.panel && menu.panel->state == MenuFrame::Open && menu.count == 2 && menu.selected == 1,
          "The missing memory card warning did not default to No");
    stepDialog(0, awl::PadStickUp);
    check(menu.selected == 0, "The warning did not switch to Yes");
    stepDialog(awl::PadA);
    for (int i = 0; i < 30 && dialog.status != DialogContents::Idle; ++i) stepDialog();
    check(dialog.status == DialogContents::Idle && menu.IsIdle() && menu.result == 0,
          "The warning did not return Yes after closing");
    check(!dialog.playback.text.data && !menu.text.data && lowArenaAllocationCount == low &&
              highArenaAllocationCount == high, "The warning retained its message or choice buffers");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    ARInit(nullptr, 0);
    ARQInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    // The common archive stays mounted until the global update object exits.
    check(new ("choice", 1) FileManager, "Cannot initialize the file manager");
    TaskManager tasks;
    Screen screen;
    InitializeGameGraphics();
    AwlCreateSoundManager("choice", 1);
    AwlCreateText("choice", 2, 0);
    FileUpdater updater;
    PreloadManager preloads;
    loadCommonFiles();
    const auto* options = GetMessageText(gMessageBank, 0x41, 0x1c);
    constexpr u32 length = 12;
    check(options && CountMessageBytes(options) == length, "The binary choice message is missing or invalid");
    checkTextBuffers(options, length);
    auto& menu = gDialogTask->dialog.playback.menu;
    checkChoice(menu, options, length, ChoiceWindow::Standard);
    checkChoice(menu, options, length, ChoiceWindow::Alternate);
    checkCardWarning();
} catch (const std::exception& error) {
    std::cerr << "Choice test failed. " << error.what() << '\n';
    return 1;
}
