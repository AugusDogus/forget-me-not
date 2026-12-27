#ifndef WLP1_STATUS_BOOK_H
#define WLP1_STATUS_BOOK_H

#include "game/ConsoleMenu.h"
#include "game/FrameSelection.h"
#include "game/GameTime.h"
#include "game/IconElement.h"
#include "game/MenuCounters.h"

struct SoundManager;
extern AgcKeys<89> frameKeys_Wlp1_34E8;
extern "C" Agc assetsGraphics;

namespace StatusBook {
struct Record {
    s32 id;
    GameTime time;
};

struct Row {
    Row() : name(1), present(0) {}
    ConsoleItem icon;
    MenuTextLabel name;
    ConsoleItem detail;
    u32 present;
};

struct Result {
    s32 current, next, status;
    s32 arguments[3];
};

struct Menu : Task, virtual MenuDialog {
    Menu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32) { return 0; }
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);
    void HandleControls(u32 repeat, u32 pressed);
    void UpdateArrows(u32 repeat, u32 pressed);
    void Update();
    void RegisterControls();
    void Scroll(s32 delta);
    void ChangeTab(s32 delta);
    void ShowHelp(s32 tab);

    SoundManager* sound;
    ConsoleItem background;
    NamedLabel tooltip;
    MoneyCounter money;
    NumberCounter fodder, fertilizer;
    IconElement up, down;
    ConsoleItem tabs[5];
    Row rows[11];
    s32 phase, first, count, tab;
    Result result;
    bool finished;
};

Point Position(u32 index);
void Place(ConsoleElement& widget, u32 index);
void SetSprite(ConsoleItem& item, u32 index);
void SetIcon(Row& row, s32 index, s32 overlay = 0);
void ShowRows(Menu*, s32 count);

extern "C" {
void StartAssetsMenuFadeIn(Menu*);
s32 PollAssetsMenuFadeIn(Menu*);
void StartAssetsMenuFadeOut(Menu*);
s32 PollAssetsMenuFadeOut(Menu*);
s32 UpdateAssetsMenu(Menu*);
s32 UpdateAssetsMenuInput(Menu*);
void PositionVisibleStatusRows(Menu*, s32 first);
void OrderStatusIdsByTime(Menu*, s32* ids, const Record*, s32 count);
s32 GetAnimalStatusIcon(Menu*, s32 id);
void BuildFamilyStatusRows(Menu*);
void BuildBuildingStatusRows(Menu*);
void BuildBarnStatusRows(Menu*);
void BuildCoopStatusRows(Menu*);
void BuildPetStatusRows(Menu*);
void SelectAssetsMenuTab(Menu*, s32 tab);
u8 GetAssetsMenuResult(Menu*, Result*);
const u8* GetDialogueSpeakerName(s32);
}
} // namespace StatusBook
#endif
