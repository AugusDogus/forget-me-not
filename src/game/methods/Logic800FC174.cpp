#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Message.h"
#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/SaveGame.h"
typedef MessageFormatter FormatContext;
#else
struct FormatContext {
    u8 data[0x24];
    s32 numbers[8];
    u32 arguments[8];
    u32 actor;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
u32 MeasureMessageNumberBytes(s32);
u8* WriteMessageNumber(u8*, s32);
}

inline Message::~Message() {}

struct TextFormatter : Message {
    TextFormatter(FormatContext* owner, u8* dst)
        : Message(8, owner->arguments), output(dst), context(owner) {}

    virtual ~TextFormatter();
    bool Unhandled(const u8* token);
    bool On00(const u8* token);
    bool On26(const u8* token);
    bool On25(const u8* token);
    bool On21(const u8* token);
    bool On24(const u8* token);
    bool On20(const u8* token);
    bool On23(const u8* token);
    bool On22(const u8* token);
    bool On27(const u8* token);
    bool On28(const u8* token);
    bool On29(const u8* token);
    bool On2A(const u8* token);
    bool On2B(const u8* token);
    bool On2C(const u8* token);
    bool On2D(const u8* token);
    bool On37(const u8* token);
    bool On38(const u8* token);

    u8* output;
    FormatContext* context;
};

TextFormatter::~TextFormatter() {}

bool TextFormatter::On2A(const u8* token) {
    s32 value;
    u8* dst = output;
    u32 index = Argument(token, 0);
    value = context->numbers[index];
    u32 length = MeasureMessageNumberBytes(value) - 1;
    u32 width = Argument(token, 1);
    u32 digits = length / 2;
    u32 padding = width > digits ? width - digits : 0;
    for (u32 i = 0; i < padding; ++i) {
        *dst++ = 2;
    }
    WriteMessageNumber(dst, value);
    output = dst + length;
    return false;
}

bool TextFormatter::On37(const u8* token) {
    s32 value;
    u8* dst = output;
    u32 operand = Argument(token, 0);
    value = operand;
    u32 length = MeasureMessageNumberBytes(value) - 1;
    *dst++ = 0x18;
    *dst++ = 2;
    *dst++ = 2;
    if (length & 1) {
        *dst++ = 2;
    }
    WriteMessageNumber(dst, value);
    dst += length;
    dst[0] = 2;
    dst[1] = 0x19;
    output = dst + 2;
    return false;
}

extern "C" u8* WriteFormattedMessage(FormatContext* owner, u8* dst, const u8* src) {
    TextFormatter visitor(owner, dst);
    while (src) {
        src = visitor.Step(src);
    }
    return visitor.output;
}

struct ByteCounter : Message {
    ByteCounter() : result(0) {}

    virtual ~ByteCounter();
    bool Unhandled(const u8* token);

    u32 result;
};

ByteCounter::~ByteCounter() {}

struct GlyphCounter : Message {
    GlyphCounter() : result(0) {}

    virtual ~GlyphCounter();
    bool On02(const u8* token);
    bool OnWide(const u8* token);

    u32 result;
};

GlyphCounter::~GlyphCounter() {}

struct LineCounter : Message {
    LineCounter() : result(0) {}

    virtual ~LineCounter();
    bool On00(const u8* token);
    bool On01(const u8* token);

    u32 result;
};

LineCounter::~LineCounter() {}

extern "C" u32 CountMessageBytes(const u8* message) {
    ByteCounter visitor;
    while (message) {
        message = visitor.Step(message);
    }
    return visitor.result;
}

struct TextCopier : Message {
    TextCopier(u8* dst, u32 capacity) : output(dst), written(0), limit(capacity) {}

    virtual ~TextCopier();
    bool Unhandled(const u8* token);

    void* output;
    u32 written;
    u32 limit;
};

TextCopier::~TextCopier() {}

extern "C" void CopyMessageTokens(u8* dst, const u8* src, u32 capacity) {
    TextCopier visitor(dst, capacity);
    while (src) {
        src = visitor.Step(src);
    }
}

extern "C" u32 CountMessageGlyphs(const u8* message) {
    GlyphCounter visitor;
    while (message) {
        message = visitor.Step(message);
    }
    return visitor.result;
}

extern "C" u32 CountMessageLines(const u8* message) {
    LineCounter visitor;
    while (message) {
        message = visitor.Step(message);
    }
    return visitor.result;
}

extern "C" u32 ResolveActorMessageIndex(const FormatContext* self, u32 index) {
    s32 chapter = gClock->Chapter();
    u32 actor;
#ifdef AWL_HOST
    s32 spouse = gSaveGame->spouse;
    actor = self->field64;
#else
    s32 spouse = Field<s32>(gSaveGame, 0x27E54);
    actor = self->actor;
#endif
    u32 row;
    switch (actor) {
    case 1:
        switch (chapter) {
        case 2:
            row = 39;
            break;
        case 3:
            row = 40;
            break;
        case 4:
        case 5:
            row = 41;
            break;
        default:
            row = actor;
            break;
        }
        break;
    case 2:
        row = spouse == 2 ? 42 : actor;
        break;
    case 3:
        row = spouse == 3 ? 43 : actor;
        break;
    case 4:
        row = spouse == 4 ? 44 : actor;
        break;
    case 9:
        switch (chapter) {
        case 0:
        case 1:
            row = actor;
            break;
        default:
            row = 45;
            break;
        }
        break;
    case 13:
        switch (chapter) {
        case 0:
        case 1:
            row = actor;
            break;
        case 2:
            row = 46;
            break;
        default:
            row = 47;
            break;
        }
        break;
    case 16:
        switch (chapter) {
        case 1:
        case 2:
            row = actor;
            break;
        default:
            row = 48;
            break;
        }
        break;
    default:
        row = actor;
        break;
    }
    return index + row * 7;
}

struct NumericField {
    const u32* table;
    u32 width;
    bool leadingZeros;
};

extern "C" {
extern const u8 lbl_80251A10[10][2];
extern const u8 lbl_80251A24[10][2];
u8* WriteMessageZeroDigit(u8*);
u8* WriteNumberFieldSpace(u8*);
u8* WriteUnpaddedNumberField(NumericField*, u8*, s32);
int abs(int);
double pow(double, double);

static inline u32 NumberWidth(const s32& value) {
    bool negative = value < 0;
    u32 digits = 1;
    s32 magnitude = abs(value);
    while (magnitude >= pow(10.0, digits)) {
        ++digits;
    }
    if (negative) {
        ++digits;
    }
    return digits;
}

u8* FormatPaddedMessageNumber(NumericField* self, u8* output, s32 value) {
    u32 padding = self->width - NumberWidth(value);
    u8* dst = output;
    typedef u8* (*Pad)(u8*);
    Pad pad = self->leadingZeros && value >= 0 ? WriteMessageZeroDigit : WriteNumberFieldSpace;
    while (padding != 0) {
        dst = pad(dst);
        --padding;
    }
    WriteUnpaddedNumberField(self, dst, value);
    return output;
}

u8* WriteNumericFieldDigits(NumericField* self, u8* dst, u32 value) {
    u32 higher = value / 10;
    u32 digit = value % 10;
    value = higher;
    if (value) {
        dst = WriteNumericFieldDigits(self, dst, value);
    }
    dst[0] = lbl_80251A10[digit][0];
    dst[1] = lbl_80251A10[digit][1];
    dst[2] = 0;
    return dst + 2;
}

u32 AccumulateMessageDigitBytes(u32 length, u32 divisor, u32 value) {
    if (value / divisor) {
        length = AccumulateMessageDigitBytes(length, divisor * 10, value);
    }
    return length + 2;
}

u8* WriteMessageDecimalDigits(u32 value, u8* dst) {
    u32 higher = value / 10;
    u32 digit = value % 10;
    if (higher) {
        dst = WriteMessageDecimalDigits(higher, dst);
    }
    dst[0] = lbl_80251A24[digit][0];
    dst[1] = lbl_80251A24[digit][1];
    dst[2] = 0;
    return dst + 2;
}
}

bool TextCopier::Unhandled(const u8* token) {
    const u32 length = Length(token);
    if (limit == 0 || written + length < limit - 1) {
        for (u32 i = 0; i < length; ++i) {
            static_cast<u8*>(output)[i] = token[i];
        }
        output = static_cast<u8*>(output) + length;
        written += length;
        return false;
    }
    *static_cast<u8*>(output) = 0;
    return true;
}

bool LineCounter::On00(const u8*) {
    ++result;
    return true;
}

bool LineCounter::On01(const u8*) {
    ++result;
    return false;
}

bool GlyphCounter::On02(const u8*) {
    ++result;
    return false;
}

bool GlyphCounter::OnWide(const u8*) {
    ++result;
    return false;
}

bool ByteCounter::Unhandled(const u8* token) {
    result += Length(token);
    return false;
}
