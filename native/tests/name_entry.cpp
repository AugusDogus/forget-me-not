#include "disc.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/LoadQueue.h"
#include "game/MessagePlayer.h"
#include "game/Preload.h"
#include "game/ResourceArchive.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/modules.h"
#include "sdk/os.h"
#include "wlp1/NameEntry.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

void InitializeGame();
struct Livestock;
struct BirdData;
extern "C" {
void InitializeNameEntryMenuAgc();
Livestock* CreateCowRecord(AnimalData*, s32, s32, s32);
BirdData* CreateBirdRecord(AnimalData*, s32, s32, s32, s32, s32, s32);
void QueueBarnAnimalPalettes();
void LoadPendingLivestockPalettes();
void AllocateAnimalModelStorage(ResidentSlots*);
void FreeAnimalModelStorage(ResidentSlots*);
void LoadChapterMotionSlots();
void LoadCharacterDesignData();
void LoadCommonFaceAnimations();
void ReleaseSharedFaceAnimations();
void ReleaseCharacterDesignData();
void ReleaseAllMotionSlots();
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

struct Subject {
    s32 index, kind, id, limit;
};

void checkEditing(NameEntry& entry) {
    const u8 original[] = {0x80, 12, 0};
    SetSavedName(entry.names, entry.subject, original);
    step(0, awl::PadLeft);
    check(entry.index == 14, "Moving left did not wrap to the last key in the row");
    step(0, awl::PadRight);
    check(entry.index == 0, "Moving right did not wrap to the first key in the row");
    for (auto button : {awl::PadX, awl::PadY, awl::PadZ}) step(button);
    check(!entry.input.length && entry.selected->id == NameEntry::KeyboardButton,
          "An unused button changed the name or focus");
    for (auto button : {awl::PadAnalogL, awl::PadAnalogR, awl::PadCUp, awl::PadCDown}) {
        step(button, button);
        check(entry.selected->id == NameEntry::AcceptButton, "Scrolling did not focus Accept");
        step(0, awl::PadUp);
    }
    for (int i = 0; i < 5; ++i) step(0, awl::PadDown);
    step(0, awl::PadLeft);
    check(entry.index == 87, "The cursor did not skip disabled keys");
    step(0, awl::PadDown);
    check(entry.selected->id == NameEntry::AcceptButton && entry.index == 0,
          "Moving past the last row did not select Accept");
    auto& dialog = gDialogTask->dialog;
    auto& menu = dialog.playback.menu;
    step(awl::PadA);
    step();
    check(dialog.status != DialogContents::Idle, "An empty name did not trigger a warning");
    for (int i = 0; i < 90 && dialog.status != DialogContents::Idle; ++i) {
        step(i % 20 == 19 ? awl::PadA : 0);
    }
    step();
    check(dialog.status == DialogContents::Idle && entry.state == NameEntry::ReadingInput &&
              !entry.input.length, "The warning did not return to the empty editor");
    step(0, awl::PadDown);
    step(awl::PadA);
    step(awl::PadB);
    check(!entry.input.length && !entry.input.text[0] && !entry.input.text[1] &&
              !entry.input.widths[0] && entry.input.end == entry.input.text,
          "Deletion left a partial character");
    step(awl::PadA);
    step(awl::PadStart);
    for (int i = 0; i < 90 && (!menu.panel || menu.panel->state != MenuFrame::Open); ++i) {
        step(i % 20 == 19 ? awl::PadA : 0);
    }
    check(menu.panel && menu.panel->state == MenuFrame::Open && menu.count == 2 && menu.selected == 0,
          "The confirmation prompt did not default to Yes");
    step(0, awl::PadStickDown);
    check(menu.selected == 1, "The confirmation prompt did not select No");
    step(awl::PadA);
    for (int i = 0; i < 30 && dialog.status != DialogContents::Idle; ++i) step();
    step();
    check(dialog.status == DialogContents::Idle && entry.state == NameEntry::ReadingInput &&
              entry.input.length == 1 &&
              !std::memcmp(GetSavedName(entry.names, entry.subject), original, sizeof(original)),
          "Declining confirmation did not preserve the entered name and the original save");
    step(0, awl::PadDown);
    step(awl::PadB);
}

void checkEditor(Subject subject) {
    gRuntimeState->field1C = subject.index;
    gSceneController->nextScene = -1;
    NameEditorScene scene(40);
    auto& entry = *scene.entry;
    check(entry.subject == subject.index && entry.limit == subject.limit && !entry.input.length &&
              entry.selected->id == NameEntry::KeyboardButton, "Unexpected initial keyboard state");
    check(entry.model.kind == subject.kind && entry.model.id == subject.id &&
              entry.model.visible == (subject.kind != 6), "Incorrect name preview");
    const auto cursor = entry.cursor.position;
    check(entry.keyboard.x == -200 && entry.keyboard.y == -16 && cursor.x == -188 && cursor.y == -4,
          "Name keyboard or cursor was misplaced");
    for (int i = 0; i < 100 && entry.state != NameEntry::ReadingInput; ++i) step();
    check(entry.state == NameEntry::ReadingInput, "Name editor failed to finish fading in");
    if (subject.index == 3) checkEditing(entry);
    const auto before = awl::gx::stats();
    step(awl::PadA);
    const auto after = awl::gx::stats();
    check(after.draws > before.draws && (after.displayLists > before.displayLists) == entry.model.visible &&
              after.unsupported == before.unsupported, "Name keyboard or model preview failed to draw");
    check(entry.input.length == 1 && entry.input.text[0] == 0x80 && entry.input.text[1] == 11 &&
              !entry.input.text[2] && entry.input.widths[0] == 2, "Incorrect letter encoding");
    step();
    check(entry.letters[0].rotation.z == 0 && entry.letters[1].rotation.z > 0 &&
              entry.letters[1].rotation.z == entry.letters[1].angularStep.z,
          "Only the next empty name slot should rotate after entering a letter");
    if (subject.index == 3) {
        // The digit zero has a zero low byte. It must not terminate the encoded name.
        for (int i = 0; i < 3; ++i) step(0, awl::PadDown);
        for (int i = 0; i < 7; ++i) step(0, awl::PadRight);
        step(awl::PadA);
        step(0, awl::PadRight);
        check(entry.input.length == 2 && entry.input.text[2] == 0x80 && !entry.input.text[3],
              "The digit zero did not use the two-byte message encoding");
    }
    for (int i = entry.input.length; i < entry.limit; ++i) step(awl::PadA);
    check(entry.input.length == entry.limit && entry.selected->id == NameEntry::AcceptButton,
          "The editor did not select Accept at the character limit");
    step(awl::PadA);
    for (int i = 0; i < 150 && entry.state != NameEntry::Finished; ++i) {
        step(i % 20 == 19 ? awl::PadA : 0);
    }
    const auto* saved = GetSavedName(entry.names, entry.subject);
    check(entry.state == NameEntry::Finished && !std::memcmp(saved, entry.input.text, entry.limit * 2) &&
              !saved[entry.limit * 2], "Confirmation did not save a terminated name");
    scene.Leave();
    check(!scene.entry && gSceneController->nextScene == -2 && scene.result.action == 23 &&
              scene.result.choice == 32 && scene.result.button == NameEntry::AcceptButton,
          "Name entry did not return the accepted result to the previous scene");
}

void checkChapter(SaveGame& save) {
    FileBuffer chapter;
    ResourceArchive archive;
    gLoadQueue->Reset();
    check(gLoadQueue->ReadCompressed("mainchapter0.arc.clz", &chapter), "Cannot queue chapter 0");
    gLoadQueue->Wait();
    check(chapter.decoded && archive.Open(chapter.buffer) && gArchives->Mount(&archive),
          "Cannot mount chapter 0");
    ResidentSlots slots;
    LoadChapterMotionSlots();
    LoadCharacterDesignData();
    LoadCommonFaceAnimations();
    check(CreateCowRecord(&save.animals, 1, -1, 6) &&
              CreateBirdRecord(&save.animals, 0, 0, -1, 1, -1, 6),
          "Failed to create livestock preview records");
    QueueBarnAnimalPalettes();
    LoadPendingLivestockPalettes();
    AllocateAnimalModelStorage(&slots);
    save.dogId = 39;
    save.catId = 41;
    constexpr Subject subjects[] = {
        {3, 6, 0, 7}, {0, 1, 0, 7}, {1, 1, 0, 7}, {2, 1, 1, 7}, {4, 0, 139, 4},
        {36, 0, 280, 4}, {37, 2, 49, 7}, {45, 2, 57, 7}, {53, 3, 39, 7}, {54, 4, 41, 7},
    };
    for (auto subject : subjects) {
        const auto low = lowArenaAllocationCount;
        const auto high = highArenaAllocationCount;
        checkEditor(subject);
        check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
              "Closing name entry retained menu resources");
    }
    FreeAnimalModelStorage(&slots);
    ReleaseCharacterDesignData();
    ReleaseSharedFaceAnimations();
    ReleaseAllMotionSlots();
    gArchives->Unmount(&archive);
    archive.Close();
    chapter.Release();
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
    AwlCreateRuntimeState("name_entry", 1, 1);
    InitializeNameEntryMenuAgc();
    SceneController scenes;
    scenes.currentScene = 40;
    scenes.lastScene = 4;
    const auto low = lowArenaAllocationCount;
    const auto high = highArenaAllocationCount;
    checkChapter(save);
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Unloading name previews leaked chapter resources");
    AwlDestroyRuntimeState();
} catch (const std::exception& error) {
    std::cerr << "Name entry test failed. " << error.what() << '\n';
    return 1;
}
