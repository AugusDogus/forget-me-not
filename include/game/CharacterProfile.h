#ifndef GAME_CHARACTER_PROFILE_H
#define GAME_CHARACTER_PROFILE_H

#include "dolphin/types.h"

class CharacterProfile {
public:
    enum { Width = 58, Average = 59, Unused = 60, NoProfile = 50 };

    explicit CharacterProfile(s32 id);
    virtual ~CharacterProfile() {}
    void Select(s32 id);
    // Valid queries are columns 0 to 57 and the two special indices above.
    u32 Get(s32 index) const;
    static s32 Index(s32 id);

private:
    const u8* values;
};

struct ProfileRow {
    s8 id;
    s8 row;
};

extern const ProfileRow profileRows[32];
extern const s8 profilesByChapter[36][6];
extern const u8 characterProfiles[49][CharacterProfile::Width];

struct ProfileRecord {
    s32 kind;
    s32 subtype;
};

#endif
