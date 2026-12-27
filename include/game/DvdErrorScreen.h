#ifndef GAME_DVD_ERROR_SCREEN_H
#define GAME_DVD_ERROR_SCREEN_H

#include "game/Dvd.h"
#include "game/Singleton.h"

struct TexturePalette;

struct DvdErrorScreen : Singleton<DvdErrorScreen, &gDvdErrorScreen> {
    DvdErrorScreen();
    virtual ~DvdErrorScreen();
    s32 status;
    TexturePalette* palette;

    bool HasError() const {
        switch (status) {
        case DVD_STATE_FATAL_ERROR:
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            return true;
        default:
            return false;
        }
    }

    bool IsFatal() const {
        switch (status) {
        case DVD_STATE_FATAL_ERROR:
            return true;
        default:
            return false;
        }
    }

    bool IsBusy() const {
        switch (status) {
        case DVD_STATE_BUSY:
            return true;
        default:
            return false;
        }
    }
};

#endif
