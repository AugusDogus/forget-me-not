#include "dolphin/types.h"
#include "game/Random.h"
#include "game/RoomDialogue.h"

struct FrameKey {
    u32 value;
    f32 time;
};

struct FrameTrack {
    u32 count;
    f32 duration;
    FrameKey keys[1];
};

struct FrameGroup {
    u32 count;
    FrameTrack** tracks;
};

struct FrameArchive {
    u32 version;
    u32 count;
    FrameGroup groups[1];
};

extern "C" {
FrameArchive* RelocateFrameArchive(void* data) {
    FrameArchive* archive = static_cast<FrameArchive*>(data);
    if (archive->version == 0xFFFFFFFF) {
        return archive;
    }
    archive->version = 0xFFFFFFFF;
    const uaddr base = reinterpret_cast<uaddr>(archive);
    for (u32 i = 0; i < archive->count; ++i) {
        u32 j;
        FrameGroup* group = &archive->groups[i];
        group->tracks = reinterpret_cast<FrameTrack**>(reinterpret_cast<uaddr>(group->tracks) + base);
        for (j = 0; j < group->count; ++j) {
            group->tracks[j] =
                reinterpret_cast<FrameTrack*>(base + reinterpret_cast<uaddr>(group->tracks[j]));
        }
    }
    return archive;
}

FrameTrack* GetFrameTrack(FrameGroup* group, u32 index) {
    return group->tracks[index];
}

void FindFrameKeyPair(FrameTrack* track, FrameKey** first, FrameKey** second, f32 time) {
    u32 i;
    for (i = 0; i < track->count - 1; ++i) {
        if (time < track->keys[i + 1].time) {
            *first = &track->keys[i];
            *second = &track->keys[(i + 1) % track->count];
            return;
        }
    }
    *first = *second = &track->keys[i];
}
}

extern "C" {
s32 childDialogueItems[2] = {0x47F, 0x480};

static inline s32 Roll(s32 first, s32 last) {
    return first + NextRandom() % (last - first + 1);
}

static inline s32 ChooseVariant(s32 entry) {
    const RoomDialogue::Range& range = roomDialogueRanges[entry];
    s32 first = range.first;
    s32 last = first + range.count - 1;
    return Roll(first, last);
}

const RoomDialogue::Variant* ChooseRoomDialogueVariant(s32 entry) {
    return &roomDialogueVariants[ChooseVariant(entry)];
}

s32 FindRoomDialogueEntry(s32 index) {
    s32 first;
    for (s32 i = 0; i < RoomDialogue::EntryCount; ++i) {
        first = roomDialogueRanges[i].first;
        s32 end = first + roomDialogueRanges[i].count;
        if (first <= index && index < end) {
            return i;
        }
    }
    return RoomDialogue::NoEntry;
}

s32 ChooseRoomDialogueVariantIndex(s32 entry) {
    s32 chosen = ChooseVariant(entry);
    return chosen;
}

bool IsChildDialogueItem(s32 item) {
    for (s32 i = 0; i < 2; ++i) {
        if (item == childDialogueItems[i]) {
            return true;
        }
    }
    return false;
}
}
