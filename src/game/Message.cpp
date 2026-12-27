#include "game/Message.h"

Message::Message(u32 count, const u32* arguments) : count(count), arguments(arguments) {}

// MWCC emits the decoder's weak copy of the Message table with an inline destructor.
#ifdef __MWERKS__
inline
#endif
Message::~Message() {}

bool Message::Unhandled(const u8*) {
    return false;
}

#define TOKEN(tag, length) \
    bool Message::On##tag(const u8* token) { return Unhandled(token); }
#include "game/MessageTags.inc"
#undef TOKEN

struct TokenVisitor {
    virtual ~TokenVisitor() {}
    void Visit(const u8* token);
#define TOKEN(tag, length) virtual void On##tag(const u8* token) = 0;
#include "game/MessageTags.inc"
#undef TOKEN
};

void TokenVisitor::Visit(const u8* token) {
    typedef void (TokenVisitor::*Handler)(const u8*);
    Handler handler;
    u8 tag = *token;
    switch (tag) {
    case 0x00: handler = &TokenVisitor::On00; break;
    case 0x01: handler = &TokenVisitor::On01; break;
    case 0x02: handler = &TokenVisitor::On02; break;
    case 0x11: handler = &TokenVisitor::On11; break;
    case 0x14: handler = &TokenVisitor::On14; break;
    case 0x13: handler = &TokenVisitor::On13; break;
    case 0x12: handler = &TokenVisitor::On12; break;
    case 0x10: handler = &TokenVisitor::On10; break;
    case 0x15: handler = &TokenVisitor::On15; break;
    case 0x16: handler = &TokenVisitor::On16; break;
    case 0x17: handler = &TokenVisitor::On17; break;
    case 0x18: handler = &TokenVisitor::On18; break;
    case 0x19: handler = &TokenVisitor::On19; break;
    case 0x26: handler = &TokenVisitor::On26; break;
    case 0x25: handler = &TokenVisitor::On25; break;
    case 0x21: handler = &TokenVisitor::On21; break;
    case 0x24: handler = &TokenVisitor::On24; break;
    case 0x20: handler = &TokenVisitor::On20; break;
    case 0x23: handler = &TokenVisitor::On23; break;
    case 0x22: handler = &TokenVisitor::On22; break;
    case 0x27: handler = &TokenVisitor::On27; break;
    case 0x28: handler = &TokenVisitor::On28; break;
    case 0x29: handler = &TokenVisitor::On29; break;
    case 0x2A: handler = &TokenVisitor::On2A; break;
    case 0x2B: handler = &TokenVisitor::On2B; break;
    case 0x2C: handler = &TokenVisitor::On2C; break;
    case 0x2D: handler = &TokenVisitor::On2D; break;
    case 0x30: handler = &TokenVisitor::On30; break;
    case 0x31: handler = &TokenVisitor::On31; break;
    case 0x34: handler = &TokenVisitor::On34; break;
    case 0x33: handler = &TokenVisitor::On33; break;
    case 0x32: handler = &TokenVisitor::On32; break;
    case 0x35: handler = &TokenVisitor::On35; break;
    case 0x36: handler = &TokenVisitor::On36; break;
    case 0x37: handler = &TokenVisitor::On37; break;
    case 0x38: handler = &TokenVisitor::On38; break;
    case 0x39: handler = &TokenVisitor::On39; break;
    case 0x40: handler = &TokenVisitor::On40; break;
    case 0x41: handler = &TokenVisitor::On41; break;
    case 0x50: handler = &TokenVisitor::On50; break;
    case 0x51: handler = &TokenVisitor::On51; break;
    case 0x52: handler = &TokenVisitor::On52; break;
    case 0x53: handler = &TokenVisitor::On53; break;
    case 0x54: handler = &TokenVisitor::On54; break;
    default:
        if ((tag & 0xF0) == 0x80) {
            handler = &TokenVisitor::OnWide;
        } else {
            handler = &TokenVisitor::OnByte;
        }
        break;
    }
    (this->*handler)(token);
}

struct Dispatch : TokenVisitor {
    explicit Dispatch(Message* message) : stop(false), message(message) {}
    bool stop;
    Message* message;

    void On00(const u8* token);
    void On01(const u8* token) { stop = message->On01(token); }
    void On02(const u8* token) { stop = message->On02(token); }
    void On11(const u8* token) { stop = message->On11(token); }
    void On14(const u8* token) { stop = message->On14(token); }
    void On13(const u8* token) { stop = message->On13(token); }
    void On12(const u8* token) { stop = message->On12(token); }
    void On10(const u8* token) { stop = message->On10(token); }
    void On15(const u8* token) { stop = message->On15(token); }
    void On16(const u8* token) { stop = message->On16(token); }
    void On17(const u8* token) { stop = message->On17(token); }
    void On18(const u8* token) { stop = message->On18(token); }
    void On19(const u8* token) { stop = message->On19(token); }
    void On26(const u8* token) { stop = message->On26(token); }
    void On25(const u8* token) { stop = message->On25(token); }
    void On21(const u8* token) { stop = message->On21(token); }
    void On24(const u8* token) { stop = message->On24(token); }
    void On20(const u8* token) { stop = message->On20(token); }
    void On23(const u8* token) { stop = message->On23(token); }
    void On22(const u8* token) { stop = message->On22(token); }
    void On29(const u8* token) { stop = message->On29(token); }
    void On2A(const u8* token) { stop = message->On2A(token); }
    void On2B(const u8* token) { stop = message->On2B(token); }
    void On2C(const u8* token) { stop = message->On2C(token); }
    void On2D(const u8* token) { stop = message->On2D(token); }
    void On27(const u8* token) { stop = message->On27(token); }
    void On28(const u8* token) { stop = message->On28(token); }
    void On30(const u8* token) { stop = message->On30(token); }
    void On31(const u8* token) { stop = message->On31(token); }
    void On34(const u8* token) { stop = message->On34(token); }
    void On33(const u8* token) { stop = message->On33(token); }
    void On32(const u8* token) { stop = message->On32(token); }
    void On35(const u8* token) { stop = message->On35(token); }
    void On36(const u8* token) { stop = message->On36(token); }
    void On37(const u8* token) { stop = message->On37(token); }
    void On38(const u8* token) { stop = message->On38(token); }
    void On39(const u8* token) { stop = message->On39(token); }
    void On41(const u8* token) { stop = message->On41(token); }
    void On40(const u8* token) { stop = message->On40(token); }
    void On50(const u8* token) { stop = message->On50(token); }
    void On51(const u8* token) { stop = message->On51(token); }
    void On52(const u8* token) { stop = message->On52(token); }
    void On53(const u8* token) { stop = message->On53(token); }
    void On54(const u8* token) { stop = message->On54(token); }
    void OnWide(const u8* token) { stop = message->OnWide(token); }
    void OnByte(const u8* token) { stop = message->OnByte(token); }
};

void Dispatch::On00(const u8* token) {
    message->On00(token);
    stop = true;
}

const u8* Message::Step(const u8* token) {
    Dispatch dispatch(this);
    dispatch.Visit(token);
    return dispatch.stop ? NULL : Next(token);
}

struct TokenLength : TokenVisitor {
    TokenLength() : size(0) {}
    u32 size;
#define TOKEN(tag, length) void On##tag(const u8*) { size = length; }
#include "game/MessageTags.inc"
#undef TOKEN
};

static inline u32 TokenSize(const u8* token) {
    TokenLength length;
    length.Visit(token);
    return length.size;
}

u32 Message::Length(const u8* token) const {
    return TokenSize(token);
}

const u8* Message::Next(const u8* token) const {
    return token + TokenSize(token);
}

// The wire format is big-endian. Operands need not be word-aligned.
static inline u16 ReadShort(const u8* p) {
#ifdef __MWERKS__
    return *reinterpret_cast<const u16*>(p);
#else
    return (u16(p[0]) << 8) | p[1];
#endif
}

static inline u32 ReadWord(const u8* p) {
#ifdef __MWERKS__
    return *reinterpret_cast<const u32*>(p);
#else
    return (u32(ReadShort(p)) << 16) | ReadShort(p + 2);
#endif
}

struct Operand : TokenVisitor {
    Operand(u32 count, const u32* arguments) : value(0), count(count), arguments(arguments) {}

    u32 value;
    u32 count;
    const u32* arguments;

#define TOKEN(tag, length) void On##tag(const u8*) {}
#include "game/MessageTags.inc"
#undef TOKEN

    void FirstByte(const u8* token);
    void FirstShort(const u8* token);
    void FirstWord(const u8* token);
    void SecondByte(const u8* token);
    void SecondShort(const u8* token);

    // A set high bit replaces a literal with an index into the argument table.
    inline void Decode(u32 raw, u32 flag) {
        if ((raw & flag) == flag) {
            u32 index = raw & ~flag;
            value = index < count ? arguments[index] : 0;
        } else {
            value = raw;
        }
    }
};

void Operand::FirstByte(const u8* token) {
    Decode(token[1], 0x80);
}

void Operand::FirstShort(const u8* token) {
    Decode(ReadShort(token + 1), 0x8000);
}

void Operand::FirstWord(const u8* token) {
    Decode(ReadWord(token + 1), 0x80000000);
}

void Operand::SecondByte(const u8* token) {
    Decode(token[2], 0x80);
}

void Operand::SecondShort(const u8* token) {
    Decode(ReadShort(token + 2), 0x8000);
}

struct FirstOperand : Operand {
    FirstOperand(u32 count, const u32* arguments) : Operand(count, arguments) {}

    void On16(const u8* token) { value = ReadWord(token + 1); }
    void On18(const u8* token) { FirstByte(token); }
    void On26(const u8* token) { FirstShort(token); }
    void On25(const u8* token) { FirstShort(token); }
    void On21(const u8* token) { FirstByte(token); }
    void On20(const u8* token) { FirstByte(token); }
    void On29(const u8* token) { FirstByte(token); }
    void On2A(const u8* token) { FirstByte(token); }
    void On2B(const u8* token) { FirstByte(token); }
    void On2C(const u8* token) { FirstShort(token); }
    void On27(const u8* token) { FirstShort(token); }
    void On28(const u8* token) { FirstShort(token); }
    void On34(const u8* token) { FirstShort(token); }
    void On33(const u8* token) { FirstShort(token); }
    void On32(const u8* token) { FirstShort(token); }
    void On35(const u8* token) { FirstByte(token); }
    void On36(const u8* token) { FirstByte(token); }
    void On37(const u8* token) { FirstWord(token); }
    void On38(const u8* token) { FirstByte(token); }
    void On41(const u8* token) { FirstByte(token); }
    void On40(const u8* token) { FirstByte(token); }
    void On50(const u8* token) { FirstByte(token); }
    void On51(const u8* token) { FirstByte(token); }
    void On52(const u8* token) { FirstWord(token); }
};

struct SecondOperand : Operand {
    SecondOperand(u32 count, const u32* arguments) : Operand(count, arguments) {}

    void On2A(const u8* token) { SecondByte(token); }
    void On41(const u8* token) { SecondByte(token); }
    void On50(const u8* token) { SecondShort(token); }
    void On51(const u8* token) { SecondShort(token); }
};

static u32 ReadFirst(const u8* token, u32 count, const u32* arguments) {
    FirstOperand operand(count, arguments);
    operand.Visit(token);
    return operand.value;
}

static u32 ReadSecond(const u8* token, u32 count, const u32* arguments) {
    SecondOperand operand(count, arguments);
    operand.Visit(token);
    return operand.value;
}

static u32 ReadNone(const u8* token, u32 count, const u32* arguments) {
    Operand operand(count, arguments);
    operand.Visit(token);
    return operand.value;
}

u32 Message::Argument(const u8* token, s32 index) const {
    typedef u32 (*Reader)(const u8*, u32, const u32*);
    Reader read;
    switch (index) {
    case 0:
        read = ReadFirst;
        break;
    case 1:
        read = ReadSecond;
        break;
    default:
        read = ReadNone;
        break;
    }
    return read(token, count, arguments);
}

Message::Message() : count(0), arguments(NULL) {}
