#include "game/Field.h"
#include "game/Scene.h"
#include "game/Virtual.h"
#include "dolphin/types.h"

extern "C" {
bool SelectKitchenPage(void*, s32);
bool PollStorageWindowResult(void*, void*);
bool PollRucksackMenuResult(void*, void*);
extern SceneController* gSceneController;

s32 PollKitchenScene(u8* self) {
    bool finished = false;
    s32 result = 0x20;
    Polymorphic<4>*& first = Field<Polymorphic<4>*>(self, 0x18);
    if (first && PollStorageWindowResult(Field<void*>(first, 0), self + 0x28)) {
        delete first;
        first = NULL;
        finished = true;
        result = Field<s32>(self, 0x2C);
    }
    Polymorphic<0x10>*& second = Field<Polymorphic<0x10>*>(self, 0x1C);
    if (second && PollRucksackMenuResult(second, self + 0x40)) {
        delete second;
        second = NULL;
        finished = true;
        result = Field<s32>(self, 0x44);
    }
    if (finished && SelectKitchenPage(self, result)) {
        gSceneController->Return();
    }
    return 0;
}

void ConfigureDiaryBeginFrameBlocks(void*);
void ConfigureDiaryEndFrameBlocks(void*);

void BeginDiarySceneFrame(u8* self) {
    ConfigureDiaryBeginFrameBlocks(self + 0x1C);
}

void EndDiarySceneFrame(u8* self) {
    ConfigureDiaryEndFrameBlocks(self + 0x1C);
}
}
