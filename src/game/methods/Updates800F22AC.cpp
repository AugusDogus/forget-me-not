#include "game/Field.h"
#include "game/Virtual.h"

struct RucksackMenu;

struct ItemMessages {
    u8 fields[0x58];
    s32 mode;
};

struct MessageRequest {
    s32 id;
    s32 item;
};

extern "C" {
void SetMenuIconItem(void*, s32);
void SetMenuIconSize(void*, s32);
extern ItemMessages* gDialogTask;

u32 UpdateRucksackPageArrows(RucksackMenu* menu) {
    u32 pages = Field<Method0<0x10, 0x60, u32> >(menu, 0).Invoke();
    const u32& page = Field<u32>(menu, 0x5490);
    bool& previousVisible = Field<bool>(menu, 0x4BBD);
    bool& nextVisible = Field<bool>(menu, 0x4D4D);
    if (page == 0) {
        previousVisible = false;
    } else {
        previousVisible = true;
    }
    if (page == pages - 1) {
        nextVisible = false;
    } else {
        nextVisible = true;
    }
    return pages;
}

void ClearRucksackMessageRequest(u8* menu, MessageRequest* request) {
    if (request->id & 0x10000000) {
        SetMenuIconItem(menu + 0x4424, 0);
        SetMenuIconSize(menu + 0x4424, 0);
    }
    Field<Method1<0x10, 0xEC, void, MessageRequest*> >(menu, 0).Invoke(request);
    gDialogTask->mode = 0;
}
}
