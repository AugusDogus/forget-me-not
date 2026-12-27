#ifndef GAME_RESIDENT_RECORD_VIEW_H
#define GAME_RESIDENT_RECORD_VIEW_H

#include "dolphin/types.h"

template <class T> struct ResidentRecordView {
#ifdef AWL_HOST
    explicit ResidentRecordView(const T* value = NULL) : record(value) {}
    virtual ~ResidentRecordView() {}
#else
    s32* vtable;
#endif
    const T* record;
};

#endif
