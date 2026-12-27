#include "game/Agc.h"
#include "game/Field.h"
#include "game/Task.h"

struct FileManager;

struct MenuTab {
    u8 field00[4];
    s32* vtable;
    u8 field08[0x10];
    AgcGroup group;
    u8 field5C[0x68 - 0x5C];
    DrawTask draw;
    u8 field80[4];
};

extern "C" {
void DetachConsoleDrawTask(DrawTask*);
void ReleaseAlternateMenuGraphics();
void ReleaseMenuShadows();
void ReleaseMenuDateLabels();
void ReleaseManagedFile(FileManager*, void*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* treasureHeader;
extern TexturePalette* treasureTextures;
extern AgcHeader* cropOutputHeader;
extern TexturePalette* cropOutputTextures;
extern s32 consoleAgcNodeVtable;
extern s32 lbl_2_data_618;
extern s32 lbl_2_data_628;
extern s32 lbl_2_data_634;
extern s32 lbl_2_data_648;
extern s32 lbl_802BAC9C;
extern s32 lbl_802CA018;
extern FileManager* gFilesAlias;

static inline void ReleaseMenuResources(AgcHeader*& header, TexturePalette*& textures) {
    if (textures) {
        CloseDisplayTexturePalette(&textures);
        textures = NULL;
    }
    if (header) {
        ReleaseManagedFile(gFilesAlias, header);
        header = NULL;
    }
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
    ReleaseMenuShadows();
}

void ReleaseDigsiteMenuResources() {
    ReleaseMenuResources(treasureHeader, treasureTextures);
}

// Each inlined base destructor checks its subobject before restoring the base vtable.
static inline void DestroyTabDrawTask(DrawTask* task) {
    if (task) {
        Field<s32*>(task, 0x10) = &lbl_2_data_648;
        if (task) {
            Field<s32*>(task, 0x10) = &lbl_2_data_634;
            if (task) {
                Field<s32*>(task, 0x10) = &lbl_2_data_628;
                DetachConsoleDrawTask(task);
            }
        }
    }
}

static inline void DestroyTabGroup(AgcGroup* group) {
    if (group) {
        Field<s32*>(group, 0) = &lbl_802CA018;
        if (group) {
            Field<s32*>(group, 0) = &lbl_2_data_618;
            if (group) {
                Field<s32*>(group, 0) = &consoleAgcNodeVtable;
            }
        }
    }
}

MenuTab* DestroyConsoleMenuTab(MenuTab* tab, s16 deleteFlag) {
    if (tab) {
        tab->vtable = &lbl_802BAC9C;
        DestroyTabDrawTask(&tab->draw);
        DestroyTabGroup(&tab->group);
        if (deleteFlag > 0) {
            ::operator delete(tab);
        }
    }
    return tab;
}

void ReleaseCropOutMenuResources() {
    ReleaseMenuResources(cropOutputHeader, cropOutputTextures);
}
}
