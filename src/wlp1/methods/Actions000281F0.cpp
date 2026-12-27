#include "game/Agc.h"
#include "game/ConsoleMenu.h"
#include "game/FileManager.h"

struct CalendarCell {
    MenuText text;
    IconPicture marker;
    IconPicture holiday;
    IconPicture market;
    u32 flags;
};

extern "C" {
void __dl__FPv(void*);
void ReleaseAlternateMenuGraphics();
void DestroyConsoleItem(IconPicture*, s16);
void DestroyTemporaryTextBuffer(MenuText*, s16);
void ReleaseManagedFile(FileManager*, void*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* seedShelfHeader;
extern TexturePalette* seedShelfTextures;
extern AgcHeader* toolShelfHeader;
extern TexturePalette* toolShelfTextures;
extern AgcHeader* feedBoxHeader;
extern TexturePalette* feedBoxTextures;
extern AgcHeader* feedBoxIconHeader;
extern TexturePalette* feedBoxIconTextures;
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
}

void ReleaseSeedShelfResources() {
    ReleaseMenuResources(seedShelfHeader, seedShelfTextures);
    ReleaseAlternateMenuGraphics();
}

void ReleaseToolShelfResources() {
    ReleaseMenuResources(toolShelfHeader, toolShelfTextures);
    ReleaseAlternateMenuGraphics();
}

void ReleaseFeedBoxResources() {
    ReleaseMenuResources(feedBoxHeader, feedBoxTextures);
    ReleaseMenuResources(feedBoxIconHeader, feedBoxIconTextures);
    ReleaseAlternateMenuGraphics();
}

CalendarCell* DestroyCalendarCell(CalendarCell* cell, s16 freeStorage) {
    if (cell) {
        DestroyConsoleItem(&cell->market, -1);
        DestroyConsoleItem(&cell->holiday, -1);
        DestroyConsoleItem(&cell->marker, -1);
        DestroyTemporaryTextBuffer(&cell->text, -1);
        if (freeStorage > 0) {
            __dl__FPv(cell);
        }
    }
    return cell;
}
}
