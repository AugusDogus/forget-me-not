#include "game/CropItem.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp2/HybridPlant.h"
#endif

struct RoomMessageBuffer {
    RoomMessageBuffer();
    explicit RoomMessageBuffer(const u8* text);
    virtual ~RoomMessageBuffer();
    u8* Data() const;
    void Reserve(u32 size);

    u32 size;
    u8* data;
};

struct RoomMessageTemplate : RoomMessageBuffer {
    explicit RoomMessageTemplate(const u8* text);
    ~RoomMessageTemplate();
};

struct RoomMessageFormat {
    RoomMessageFormat();

    virtual ~RoomMessageFormat() {}

    u32 Size(const u8* format);
    u8* Write(u8* output, const u8* format);

    const u8* strings[8];
    s32 values[8];
    s32 messages[8];
    s32 field64;
};

#ifdef AWL_HOST
typedef Hybrid::Result RoomCropResult;
#else
struct RoomCropResult : RoomMessageBuffer {
    s32 first;
    s32 second;
    s32 item;
    s32 type;
    s32 field1C;
    u8 field20[3];
    bool discovered;
};
#endif

extern "C" {
extern void* gMessageBank;
const u8* GetMessageText(void*, u8, u32);
const u8* GetItemName(s32);
const void* ChooseRoomDialogueVariant(s32);
bool HasLowCropAppraisalRating(s32);
#ifdef AWL_HOST
s16 GetCropSeedId(const CropItem*);
#else
s32 GetCropSeedId(const CropItem*);
#endif
}

static inline s32 MessageId(s32 index) {
    return Field<s16>(ChooseRoomDialogueVariant(index), 0x12);
}

static inline void FormatMessage(RoomMessageFormat& args, RoomMessageBuffer& out,
                                 const RoomMessageBuffer& format) {
    out.Reserve(args.Size(format.Data()));
    args.Write(out.Data(), format.Data());
}

#ifdef AWL_HOST
static inline void FormatMessage(RoomMessageFormat& args, Hybrid::Result& result,
                                 const RoomMessageBuffer& format) {
    result.text.Reserve(args.Size(format.Data()));
    args.Write(result.text.data, format.Data());
}
#endif

extern "C" bool FormatHybridGrowingSeasons(void*, RoomMessageBuffer& out, s32 item);

extern "C" void FormatHybridCrossingResult(void* self, RoomCropResult& result) {
    void* messages = gMessageBank;
    RoomMessageBuffer seasons;
    RoomMessageFormat args;
    s32 intro;
    switch (result.type) {
    case 0:
    default:
        intro = 0x22;
        break;
    case 1:
        intro = 0x1C;
        break;
    case 2:
        intro = 0x13;
        break;
    case 3:
        intro = 0x21;
        break;
    case 4:
        intro = 0xE;
        break;
    }
    args.messages[0] = MessageId(intro);

    s32 description;
    switch (result.type) {
    case 0:
    default:
        description = 0x24;
        break;
    case 1:
        description = 0x1E;
        break;
    case 2:
        description = 0x15;
        break;
    case 3:
        description = 0x23;
        break;
    case 4:
        description = 0x11;
        break;
    }
    args.strings[1] = GetItemName(result.item);
    args.messages[1] = MessageId(description);

    s32 seasonLine;
    switch (result.type) {
    case 0:
    default:
        seasonLine = 0x1F;
        break;
    case 1:
    case 4:
        seasonLine = 0x2A;
        break;
    case 2:
    case 3:
        seasonLine = 0x28;
        break;
    }
    FormatHybridGrowingSeasons(self, seasons, result.item);
    args.strings[2] = seasons.Data();
    args.messages[2] = MessageId(seasonLine);

    RoomMessageTemplate format(GetMessageText(messages, 0x24, 0x3F));
    FormatMessage(args, result, format);
}

extern "C" void FormatHybridCropInspection(void* self, RoomCropResult& result) {
    s32 item = result.first;
    void* messages = gMessageBank;
    RoomMessageBuffer seasons;
    RoomMessageFormat args;
    s32 line;
    const ItemInfo* info = &itemTable[item];
    s32 category = info->field18[2];
    switch (category) {
    case 1:
        line = 0x4F;
        break;
    case 2:
        line = 0x50;
        break;
    case 3:
        line = 0x51;
        break;
    case 4:
        line = 0x52;
        break;
    case 5:
    default:
        line = 0x53;
        break;
    }

    FormatHybridGrowingSeasons(self, seasons, result.first);
    if (HasLowCropAppraisalRating(result.first)) {
        args.strings[0] = GetMessageText(messages, 0x41, line);
        args.messages[0] = MessageId(0xB);
        args.strings[1] = GetItemName(result.first);
        args.messages[1] = MessageId(0xD);
        args.messages[2] = MessageId(0x10);
        result.discovered = true;
    } else {
        args.strings[0] = GetItemName(result.first);
        args.messages[0] = MessageId(0x16);
        args.strings[1] = GetMessageText(messages, 0x41, line);
        args.messages[1] = MessageId(0x12);
        args.strings[2] = seasons.Data();
        args.messages[2] = MessageId(2);
    }
    RoomMessageTemplate format(GetMessageText(messages, 0x24, 0x3F));
    FormatMessage(args, result, format);
}

extern "C" bool FormatHybridGrowingSeasons(void*, RoomMessageBuffer& out, s32 item) {
    CropItem crop(NoItem);
    if (!crop.Set(item)) {
        return false;
    }
    crop.Set(GetCropSeedId(&crop));

    void* messages = gMessageBank;
    RoomMessageFormat args;
    s32 count = 0;
    if (crop.GrowsIn(0)) {
        args.strings[count] = GetMessageText(messages, 0x41, 0x54);
        ++count;
    }
    if (crop.GrowsIn(1)) {
        args.strings[count] = GetMessageText(messages, 0x41, 0x55);
        ++count;
    }
    if (crop.GrowsIn(2)) {
        args.strings[count] = GetMessageText(messages, 0x41, 0x56);
        ++count;
    }
    if (crop.GrowsIn(3)) {
        args.strings[count] = GetMessageText(messages, 0x41, 0x57);
        ++count;
    }
    for (s32 i = count; i < 4; ++i) {
        args.strings[i] = GetMessageText(messages, 0x41, 0x58);
    }
    RoomMessageBuffer format(GetMessageText(messages, 0x24, 0x40));
    FormatMessage(args, out, format);
    return true;
}
