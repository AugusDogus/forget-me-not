#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
u8 SelectLivingRoomPage(void*, s32);
u8 PollNameEntryResult(void*, void*);
u8 PollShopMenuResult(void*, void*);
u8 GetOrderMenuResult(void*, void*);
u8 SelectSystemScenePage(void*, s32);
u8 GetStallMenuResult(void*, void*);
u8 GetAlarmMenuResult(void*, void*);
u8 GetCalendarResult(void*, void*);
u8 GetRecordsScreenResult(void*, s32);
u8 GetAssetsMenuResult(void*, void*);
u8 GetCardMenuResult(void*, void*);
u8 GetTitleScreenTransition(void*, void*);
u8 GetLogoScreenTransition(void*, void*);
u8 GetConsoleMovieTransition(void*, void*);
u8 SelectFoodStockRoomPage(void*, s32);
u8 PollStorageWindowResult(s32, void*);
u8 PollRoomTelevisionResult(void*, void*);
void SetGameFrameCallback(s32);
#ifndef AWL_HOST
void ChangeRucksackItemAtPosition(s32, s32, s32, s32, s32, s32);
#endif
void OnConsoleSceneExit();
#ifndef AWL_HOST
s32 GetNumberPickerValue(void*);
#endif
u8 PollRucksackMenuResult(void*, void*);
u8 IsFileUpdateDone(s32);
void RequestSceneChange(s32, s32, s32);
void RequestSceneReturn(s32);
void PrepareChapterEnding(s32);
extern s32 gFileUpdater;
extern s32 gSceneController;
extern void* gClockAlias;

s32 PollFoodStockRoomScene(u8* self) {
    s32 value;
    s32* value2;
    s32* value3;
    u8 value4;
    u8* value5;
    u8* value6;
    u8* value7;
    u8* value8;
    u8* value9;
    u8* value10;
    u8* value11;
    u8* value12;
    u8* value13;
    u8* value14;

    value4 = 0;
    value2 = Field<s32*>(self, 0x18);
    value = 0x20;
    if ((value2 != NULL) && (PollStorageWindowResult(*value2, self + 0x38) != 0)) {
        value3 = Field<s32*>(self, 0x18);
        delete reinterpret_cast<Polymorphic<0x4>*>(value3);
        value4 = 1;
        Field<s32*>(self, 0x18) = NULL;
        value = Field<s32>(self, 0x3C);
    }
    value8 = Field<u8*>(self, 0x1C);
    if ((value8 != NULL) && (PollShopMenuResult(value8, self + 0x50) != 0)) {
        value9 = Field<u8*>(self, 0x1C);
        delete reinterpret_cast<Polymorphic<0x10>*>(value9);
        value4 = 1;
        Field<u8*>(self, 0x1C) = NULL;
        value = Field<s32>(self, 0x54);
    }
    value10 = Field<u8*>(self, 0x20);
    if ((value10 != NULL) && (PollStorageWindowResult(Field<s32>(value10, 0), self + 0x68) != 0)) {
        value11 = Field<u8*>(self, 0x20);
        delete reinterpret_cast<Polymorphic<0x4>*>(value11);
        value4 = 1;
        Field<u8*>(self, 0x20) = NULL;
        value = Field<s32>(self, 0x6C);
    }
    value12 = Field<u8*>(self, 0x24);
    if ((value12 != NULL) && (PollStorageWindowResult(Field<s32>(value12, 0), self + 0x80) != 0)) {
        value13 = Field<u8*>(self, 0x24);
        delete reinterpret_cast<Polymorphic<0x4>*>(value13);
        value4 = 1;
        Field<u8*>(self, 0x24) = NULL;
        value = Field<s32>(self, 0x84);
    }
    value14 = Field<u8*>(self, 0x28);
    if ((value14 != NULL) && (GetOrderMenuResult(value14, self + 0x98) != 0)) {
        value5 = Field<u8*>(self, 0x28);
        delete reinterpret_cast<Polymorphic<0x10>*>(value5);
        value4 = 1;
        Field<u8*>(self, 0x28) = NULL;
        value = Field<s32>(self, 0x9C);
    }
    value6 = Field<u8*>(self, 0x2C);
    if ((value6 != NULL) && (GetStallMenuResult(value6, self + 0xB0) != 0)) {
        value7 = Field<u8*>(self, 0x2C);
        delete reinterpret_cast<Polymorphic<0x10>*>(value7);
        value4 = 1;
        Field<u8*>(self, 0x2C) = NULL;
        value = Field<s32>(self, 0xB4);
    }
    if ((value4 != 0) && (SelectFoodStockRoomPage(self, value) != 0)) {
        RequestSceneReturn(gSceneController);
    }
    return 0;
}

s32 PollLivingRoomScene(u8* self) {
    s32 value;
    u8 value2;
    u8* value3;
    u8* value4;
    u8* value5;
    u8* value6;
    u8* value7;
    u8* value8;
    u8* value9;
    u8* value10;
    u8* value11;
    u8* value12;
    u8* value13;
    u8* value14;

    value2 = 0;
    value3 = Field<u8*>(self, 0x18);
    value = 0x20;
    if ((value3 != NULL) && (GetAlarmMenuResult(value3, self + 0x3C) != 0)) {
        value7 = Field<u8*>(self, 0x18);
        delete reinterpret_cast<Polymorphic<0x10>*>(value7);
        value2 = 1;
        Field<u8*>(self, 0x18) = NULL;
        value = Field<s32>(self, 0x40);
    }
    value8 = Field<u8*>(self, 0x1C);
    if ((value8 != NULL) && (GetCalendarResult(value8, self + 0x54) != 0)) {
        value9 = Field<u8*>(self, 0x1C);
        delete reinterpret_cast<Polymorphic<0x10>*>(value9);
        value2 = 1;
        Field<u8*>(self, 0x1C) = NULL;
        value = Field<s32>(self, 0x58);
    }
    value10 = Field<u8*>(self, 0x20);
    if ((value10 != NULL) && (GetAssetsMenuResult(value10, self + 0x6C) != 0)) {
        value11 = Field<u8*>(self, 0x20);
        delete reinterpret_cast<Polymorphic<0x10>*>(value11);
        value2 = 1;
        Field<u8*>(self, 0x20) = NULL;
        value = Field<s32>(self, 0x70);
    }
    value12 = Field<u8*>(self, 0x24);
    if ((value12 != NULL) && (GetCardMenuResult(value12, self + 0x84) != 0)) {
        value13 = Field<u8*>(self, 0x24);
        delete reinterpret_cast<Polymorphic<0x10>*>(value13);
        value2 = 1;
        Field<u8*>(self, 0x24) = NULL;
        value = Field<s32>(self, 0x88);
        OnConsoleSceneExit();
    }
    value14 = Field<u8*>(self, 0x28);
    if ((value14 != NULL) && (PollRoomTelevisionResult(value14, self + 0x9C) != 0)) {
        value4 = Field<u8*>(self, 0x28);
        delete reinterpret_cast<Polymorphic<0x10>*>(value4);
        value2 = 1;
        Field<u8*>(self, 0x28) = NULL;
        value = Field<s32>(self, 0xA0);
    }
    value5 = Field<u8*>(self, 0x2C);
    if ((value5 != NULL) && (PollRucksackMenuResult(value5, self + 0xB4) != 0)) {
        value6 = Field<u8*>(self, 0x2C);
        delete reinterpret_cast<Polymorphic<0x10>*>(value6);
        value2 = 1;
        Field<u8*>(self, 0x2C) = NULL;
        value = Field<s32>(self, 0xB8);
    }
    if ((value2 != 0) && (SelectLivingRoomPage(self, value) != 0)) {
        RequestSceneReturn(gSceneController);
    }
    return 0;
}

s32 PollDiaryScene(void* self) {
    void* value;

    if (((void*)Field<void*>(self, 0x18) != NULL) && (IsFileUpdateDone(gFileUpdater) != 0) &&
        (GetRecordsScreenResult(Field<void*>(self, 0x18), 0) != 0)) {
        SetGameFrameCallback(0);
        value = Field<void*>(self, 0x18);
        delete reinterpret_cast<Polymorphic<0x10>*>(value);
        Field<void*>(self, 0x18) = NULL;
        if (Field<u8>(gClockAlias, 0xC) != 0) {
            Field<u8>(gClockAlias, 0xC) = 0U;
            PrepareChapterEnding(gSceneController);
        } else {
            RequestSceneReturn(gSceneController);
        }
    }
    return 0;
}

#ifndef AWL_HOST
s32 PollNameEntryScene(u8* self) {
    u8* value;
    u8* value2;

    value = Field<u8*>(self, 0x18);
    if ((value != NULL) && (PollNameEntryResult(value, self + 0x1C) != 0)) {
        value2 = Field<u8*>(self, 0x18);
        delete reinterpret_cast<Polymorphic<0x10>*>(value2);
        Field<u8*>(self, 0x18) = NULL;
        RequestSceneReturn(gSceneController);
    }
    return 0;
}

s32 PollSystemScene(u8* self) {
    s32 value;
    u8 value2;
    u8* value3;
    u8* value4;
    u8* value5;
    u8* value6;
    u8* value7;
    u8* value8;
    u8* value9;
    u8* value10;
    u8* value11;
    u8* value12;
    u8* value13;
    u8* value14;

    value2 = 0;
    value3 = Field<u8*>(self, 0x18);
    value = 0x20;
    if ((value3 != NULL) && (GetLogoScreenTransition(value3, self + 0x38) != 0)) {
        value7 = Field<u8*>(self, 0x18);
        delete reinterpret_cast<Polymorphic<0x10>*>(value7);
        value2 = 1;
        Field<u8*>(self, 0x18) = NULL;
        value = Field<s32>(self, 0x3C);
    }
    value8 = Field<u8*>(self, 0x1C);
    if ((value8 != NULL) && (GetTitleScreenTransition(value8, self + 0x50) != 0)) {
        value9 = Field<u8*>(self, 0x1C);
        delete reinterpret_cast<Polymorphic<0x10>*>(value9);
        value2 = 1;
        Field<u8*>(self, 0x1C) = NULL;
        value = Field<s32>(self, 0x54);
    }
    value10 = Field<u8*>(self, 0x20);
    if ((value10 != NULL) && (GetConsoleMovieTransition(value10, self + 0x68) != 0)) {
        value11 = Field<u8*>(self, 0x20);
        delete reinterpret_cast<Polymorphic<0x10>*>(value11);
        value2 = 1;
        Field<u8*>(self, 0x20) = NULL;
        value = Field<s32>(self, 0x6C);
    }
    value12 = Field<u8*>(self, 0x24);
    if ((value12 != NULL) && (GetCardMenuResult(value12, self + 0x80) != 0)) {
        value13 = Field<u8*>(self, 0x24);
        delete reinterpret_cast<Polymorphic<0x10>*>(value13);
        value2 = 1;
        Field<u8*>(self, 0x24) = NULL;
        value = Field<s32>(self, 0x84);
    }
    value14 = Field<u8*>(self, 0x28);
    if ((value14 != NULL) && (GetCardMenuResult(value14, self + 0x98) != 0)) {
        value4 = Field<u8*>(self, 0x28);
        delete reinterpret_cast<Polymorphic<0x10>*>(value4);
        value2 = 1;
        Field<u8*>(self, 0x28) = NULL;
        value = Field<s32>(self, 0x9C);
    }
    value5 = Field<u8*>(self, 0x2C);
    if ((value5 != NULL) && (GetConsoleMovieTransition(value5, self + 0xB0) != 0)) {
        value6 = Field<u8*>(self, 0x2C);
        delete reinterpret_cast<Polymorphic<0x10>*>(value6);
        value2 = 1;
        Field<u8*>(self, 0x2C) = NULL;
        value = Field<s32>(self, 0xB4);
    }
    if ((value2 != 0) && (SelectSystemScenePage(self, value) != 0)) {
        if (value == 0x21) {
            RequestSceneChange(gSceneController, 0, 0);
        } else if (value != 0x22) {
            RequestSceneReturn(gSceneController);
        }
    }
    return 0;
}

#endif

u8 BeginDigsiteSelection(void* self) {
    u8 value;

    value = reinterpret_cast<Method0<0x10, 0x54, u8>*>(self)->Invoke();
    if (value == 0) {
        value = reinterpret_cast<Method0<0x10, 0x5c, u8>*>(self)->Invoke();
    }
    Field<s32>(self, 0x5488) = 3;
    return value;
}

#ifndef AWL_HOST
u8 BeginSeedInSelection(void* self) {
    u8 value;

    value = reinterpret_cast<Method0<0x10, 0x54, u8>*>(self)->Invoke();
    if (value == 0) {
        value = reinterpret_cast<Method0<0x10, 0x5c, u8>*>(self)->Invoke();
    }
    Field<s32>(self, 0x5488) = 3;
    return value;
}

s32 ConfirmSeedInQuantity(u8* self) {
    s32 value;
    u8** value2;
    u8** value3;

    value = GetNumberPickerValue(self + 0x5608);
    ChangeRucksackItemAtPosition(Field<s32>(self, 0x547C), Field<s32>(self, 0x5F24), value, -1,
                Field<s32>(self, 0x548C), Field<s32>(self, 0x5F2C));
    Field<s32>(self, 0x5F28) = (s32)(Field<s32>(self, 0x5F28) - value);
    value2 = Field<u8**>(self, 0x4C);
    reinterpret_cast<Method0<0x0, 0x10, s32>*>(value2)->Invoke();
    value3 = Field<u8**>(self, 0x4C);
    reinterpret_cast<Method3<0x0, 0xc, s32, s32, s32, s32>*>(value3)->Invoke(3, 0, 0);
    return reinterpret_cast<Method0<0x10, 0x64, s32>*>(self)->Invoke();
}

u8 BeginCropOutSelection(void* self) {
    u8 value;

    value = reinterpret_cast<Method0<0x10, 0x54, u8>*>(self)->Invoke();
    if (value == 0) {
        value = reinterpret_cast<Method0<0x10, 0x5c, u8>*>(self)->Invoke();
    }
    Field<s32>(self, 0x5488) = 3;
    return value;
}
#endif
}
