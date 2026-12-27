#ifndef GAME_FRAME_ARCHIVE_H
#define GAME_FRAME_ARCHIVE_H

#include "game/KeyTrack.h"

struct IndexKey {
    s32 index;
    f32 time;
};

typedef KeyTrack<IndexKey> IndexTrack;
struct FrameTrack : IndexTrack::Data {};

struct FrameGroup {
    u32 count;
    FrameTrack** tracks;
};

struct FrameArchive {
    u32 version;
    u32 count;
    FrameGroup groups[1];
};

#endif
