#include "wlp1/StorageMenu.h"

struct StorageWindow {
    u8 field00[0xEB4];
    StorageIcon icon;
};

struct StorageRequest {
    s32 id, item;
};

struct DialogTask {
    u8 field00[0x58];
    s32 state;
};

extern "C" {
void SetMenuIconItem(StorageIcon*, s32);
void SetMenuIconSize(StorageIcon*, s32);
extern DialogTask* gDialogTask;

void HideStorageRequest(StorageWindow* menu, const StorageRequest* request) {
    if (request->id & 0x10000000) {
        SetMenuIconItem(&menu->icon, 0);
        SetMenuIconSize(&menu->icon, 0);
    }
    gDialogTask->state = 0;
}
}
