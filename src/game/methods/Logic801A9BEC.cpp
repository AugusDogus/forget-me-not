#include "game/LinkProtocol.h"
#include "game/Memory.h"
#include "game/Task.h"
#include "game/Field.h"
#include "dolphin/types.h"

struct LinkData {
    u8* outgoing;
    u8* incoming;
    u8 header[8];
    u8 id[4];
    LinkSource* profile;
};

struct LinkFlags : BitMask<4> {
    LinkFlags() {
        Clear();
    }
};

struct PlayerData {
    u8 data00[0x23b4];
    PackedArray flags;
};

struct SaveData {
    u8 data00[0x10000];
    PlayerData player;
};

extern "C" {
extern SaveData* gSaveGame;
extern const u8 lbl_802965F8[22];
u32 GetOutgoingLinkSize(LinkData*);
u32 GetIncomingLinkSize(LinkData*);
u32 EncodeLinkNameCharacter(u16);
u16 DecodeLinkNameCharacter(u8);
u32 ReadLinkIdLittleEndian(const u8*);
void DecodeLinkName(u8*, const u8*);
PriorityBit GetPriorityMaskBit(PackedArray*, u32);

LinkData* ConstructLinkPacket(LinkData* self, LinkSource* profile) {
    self->profile = profile;
    self->outgoing = new ("LinkDataManager.cpp", 35) u8[GetOutgoingLinkSize(self)];
    self->incoming = new ("LinkDataManager.cpp", 36) u8[GetIncomingLinkSize(self)];
    return self;
}

void ApplyIncomingLinkData(LinkData* self, u8* categories) {
    u32 points = 0;
    u8 name[256];
    self->profile->SetId(ReadLinkIdLittleEndian(self->id));
    DecodeLinkName(name, self->incoming);
    self->profile->SetName(name);
    DecodeLinkName(name, self->incoming + 13);
    self->profile->SetFarm(name);
    DecodeLinkName(name, self->incoming + 26);
    self->profile->SetPet(name);
    {
        const u8* data = self->incoming + 39;
        bool found;
        LinkFlags flags;
        flags.Load(32, data);
        for (u32 i = 0; i < 10; ++i) {
            found = GetPriorityMaskBit(&flags, i).value != 0;
            if (found) {
                ++points;
                self->profile->SetFlag(i, true);
            }
        }
        for (u32 i = 0; i < 22; ++i) {
            bool enabled = GetPriorityMaskBit(&flags, i).value != 0;
            if (enabled) {
                ++points;
            }
            self->profile->SetFlag(i, GetPriorityMaskBit(&flags, i).value != 0);
        }
    }
    u32 total = points + self->profile->Points();
    if (total >= 40) {
        total = 40;
    }
    self->profile->SetPoints(total);

    u32 i;
    PlayerData* player = &gSaveGame->player;
    for (u32 group = 0; group < 4; ++group) {
        categories[group] = 0;
    }
    for (i = 0; i < 22; ++i) {
        if (player->flags.Get(i)) {
            categories[lbl_802965F8[i]] = 1;
        }
    }
}

void CopyLinkDataBytes(u8* dest, const u8* source, u32 size) {
    for (u32 i = 0; i < size; ++i) {
        *dest++ = *source++;
    }
}

void WriteLinkIdLittleEndian(u8* out, u32 value) {
    out[0] = value;
    out[1] = value >> 8;
    out[2] = value >> 16;
    out[3] = value >> 24;
}

u32 ReadLinkIdLittleEndian(const u8* data) {
    return data[0] | ((u32)data[1] << 8) | ((u32)data[2] << 16) | ((u32)data[3] << 24);
}

void EncodeLinkName(u8* dest, const u8* source) {
    int i = 0;
    const u8* text = source;
    for (; i < 12; ++i) {
        u16 code = *text;
        if (!*text) {
            break;
        }
        if (*text >= 0x80) {
            code = (text[0] << 8) | text[1];
            text += 2;
        } else {
            ++text;
        }
        u8 value = EncodeLinkNameCharacter(code);
        if (!value) {
            dest[i] = 0;
            break;
        }
        dest[i] = value;
    }
    for (; i < 13; ++i) {
        dest[i] = 0;
    }
}

void DecodeLinkName(u8* dest, const u8* source) {
    int i = 0;
    u8* text = dest;
    for (; i < 12; ++i) {
        if (!source[i]) {
            break;
        }
        u16 code = DecodeLinkNameCharacter(source[i]);
        if (!code) {
            break;
        }
        if (code >= 0x8000) {
            text[0] = code >> 8;
            text[1] = code;
            text += 2;
        } else {
            *text++ = code;
        }
    }
    *text = 0;
}

void SetReceivedLinkFlag(LinkSource*, u32 index, u8 enabled) {
    PlayerData* player = &gSaveGame->player;
    if (enabled) {
        GetPriorityMaskBit(&player->flags, index).value = 1;
    } else {
        GetPriorityMaskBit(&player->flags, index).value = 0;
    }
}

s64 OSGetTime();
bool TryOpenDialogueWindow(u8*, s32, s32, u32, s32, s32, u8, void (*)(u32));
extern u8* gDialogTask;
extern u32 padCopyStatus[];
}
#ifndef AWL_HOST
extern u32 __OSBusClock : 0x800000F8;
#endif

struct GbaDialog {
    u8 data[sizeof(LinkProtocol)];
    bool shown;
    s64 start;

    void Show(u32 index, u8 flags) {
        u8* message = gDialogTask;
        if (!shown) {
            shown = TryOpenDialogueWindow(message, 0, 6, index, -1, 0x70, flags, NULL);
        }
    }

    void ShowDelayed(u32 index) {
        if ((OSGetTime() - start) / ((__OSBusClock / 4) / 1000) >= 100) {
            Show(index, 1);
        }
    }

    s32 Prompt(u32 index) {
        Show(index, 0);
        u8* message = gDialogTask;
        if (Field<s32>(message, 0x48) == 0) {
            switch (Field<s32>(message, 0x1C0)) {
            case 0:
                return 2;
            case 1:
                return 3;
            }
        }
        return 0;
    }
};

extern "C" {
s32 PollGameLinkConnectDialog(GbaDialog* self) {
    self->ShowDelayed(0x46);
    return (padCopyStatus[0] >> 9) & 1;
}

s32 PollGameLinkHeaderDialog(GbaDialog* self) {
    self->ShowDelayed(0x48);
    return 0;
}

s32 PollGameLinkReplyDialog(GbaDialog* self) {
    self->ShowDelayed(0x48);
    return 0;
}

s32 PollGameLinkConfirmDialog(GbaDialog* self) {
    return self->Prompt(0x49);
}

s32 PollGameLinkDecisionDialog(GbaDialog* self) {
    self->ShowDelayed(0x47);
    return (padCopyStatus[0] >> 9) & 1;
}

s32 PollGameLinkDataDialog(GbaDialog* self) {
    self->ShowDelayed(0x48);
    return 0;
}

s32 PollGameLinkErrorDialog(GbaDialog* self) {
    return self->Prompt(0x4A);
}
}

struct GbaWord {
    u8 bytes[4];

    u32 Value() const {
        return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (u32(bytes[3]) << 24);
    }
};

struct GbaPeer {
    GbaWord header;
    GbaWord id;
};

struct GbaLink {
    s32* vtable;
    u8 data[2 * sizeof(LinkStage*) + 2 * sizeof(u32)];
    GbaPeer* peer;
    GbaWord id;
    GbaWord flags;
};

extern "C" {
u32 GetGbaLinkError();
void FinalizeGbaLinkWorker();

bool WasCableLinkCancelled(const GbaLink*) {
    switch (s32(GetGbaLinkError())) {
    case 10:
        return true;
    default:
        return false;
    }
}

bool HasCableLinkFailed(const GbaLink*) {
    switch (s32(GetGbaLinkError())) {
    case 0:
    case 10:
        return false;
    default:
        return true;
    }
}

bool CheckCableLinkReply(const GbaLink* self) {
    if (self->peer->id.Value() == self->id.Value() || self->peer->id.Value() == 0 ||
        self->flags.Value() == 0) {
        return true;
    }
    return false;
}

bool DoesCableLinkNeedConfirmation(const GbaLink* self) {
    if (self->peer->id.Value() != 0 && self->peer->id.Value() != self->id.Value()) {
        return true;
    }
    return false;
}
}

CableLink::~CableLink() {
    FinalizeGbaLinkWorker();
}

GameLink::~GameLink() {}
