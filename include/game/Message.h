#ifndef GAME_MESSAGE_H
#define GAME_MESSAGE_H

#include "dolphin/types.h"

// The caller supplies a complete, zero-terminated message and a table of
// substitution values. The game walks tokens, so operand bytes may be zero.
class Message {
public:
    Message();
    Message(u32 count, const u32* arguments);
    virtual ~Message();
    virtual bool Unhandled(const u8* token);
    // This interface puts 0x27 and 0x28 before 0x29. The internal
    // visitor, used for decoding and length calculations, puts them after 0x2D.
    virtual bool On00(const u8* token);
    virtual bool On01(const u8* token);
    virtual bool On02(const u8* token);
    virtual bool On11(const u8* token);
    virtual bool On14(const u8* token);
    virtual bool On13(const u8* token);
    virtual bool On12(const u8* token);
    virtual bool On10(const u8* token);
    virtual bool On15(const u8* token);
    virtual bool On16(const u8* token);
    virtual bool On17(const u8* token);
    virtual bool On18(const u8* token);
    virtual bool On19(const u8* token);
    virtual bool On26(const u8* token);
    virtual bool On25(const u8* token);
    virtual bool On21(const u8* token);
    virtual bool On24(const u8* token);
    virtual bool On20(const u8* token);
    virtual bool On23(const u8* token);
    virtual bool On22(const u8* token);
    virtual bool On27(const u8* token);
    virtual bool On28(const u8* token);
    virtual bool On29(const u8* token);
    virtual bool On2A(const u8* token);
    virtual bool On2B(const u8* token);
    virtual bool On2C(const u8* token);
    virtual bool On2D(const u8* token);
    virtual bool On30(const u8* token);
    virtual bool On31(const u8* token);
    virtual bool On34(const u8* token);
    virtual bool On33(const u8* token);
    virtual bool On32(const u8* token);
    virtual bool On35(const u8* token);
    virtual bool On36(const u8* token);
    virtual bool On37(const u8* token);
    virtual bool On38(const u8* token);
    virtual bool On39(const u8* token);
    virtual bool On41(const u8* token);
    virtual bool On40(const u8* token);
    virtual bool On50(const u8* token);
    virtual bool On51(const u8* token);
    virtual bool On52(const u8* token);
    virtual bool On53(const u8* token);
    virtual bool On54(const u8* token);
    virtual bool OnWide(const u8* token);
    virtual bool OnByte(const u8* token);

    const u8* Step(const u8* token);
    u32 Length(const u8* token) const;
    const u8* Next(const u8* token) const;
    u32 Argument(const u8* token, s32 index) const;

private:
    u32 count;
    const u32* arguments;
};

#endif
