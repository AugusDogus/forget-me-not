#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/LinkProtocol.h"

LinkStage virtualCommandsTable0 = {
    &LinkProtocol::EnterConnect, &LinkProtocol::UpdateConnect, &LinkProtocol::SetupConnect,
    &LinkProtocol::PollConnect, &LinkProtocol::DrawConnect,
};
LinkStage virtualCommandsTable1 = {
    &LinkProtocol::EnterExchangeHeader, &LinkProtocol::UpdateExchangeHeader,
    &LinkProtocol::SetupExchangeHeader, &LinkProtocol::PollExchangeHeader, &LinkProtocol::DrawExchangeHeader,
};
LinkStage virtualCommandsTable2 = {
    &LinkProtocol::EnterCheckReply, &LinkProtocol::UpdateCheckReply, &LinkProtocol::SetupCheckReply,
    &LinkProtocol::PollCheckReply, &LinkProtocol::DrawCheckReply,
};
LinkStage virtualCommandsTable3 = {
    &LinkProtocol::EnterConfirm, &LinkProtocol::UpdateConfirm, &LinkProtocol::SetupConfirm,
    &LinkProtocol::PollConfirm, &LinkProtocol::DrawConfirm,
};
LinkStage virtualCommandsTable4 = {
    &LinkProtocol::EnterSendDecision, &LinkProtocol::UpdateSendDecision, &LinkProtocol::SetupSendDecision,
    &LinkProtocol::PollSendDecision, &LinkProtocol::DrawSendDecision,
};
LinkStage virtualCommandsTable5 = {
    &LinkProtocol::EnterExchangeData, &LinkProtocol::UpdateExchangeData, &LinkProtocol::SetupExchangeData,
    &LinkProtocol::PollExchangeData, &LinkProtocol::DrawExchangeData,
};
LinkStage virtualCommandsTable6 = {
    &LinkProtocol::EnterFinished, &LinkProtocol::UpdateFinished, &LinkProtocol::SetupFinished,
    &LinkProtocol::PollFinished, &LinkProtocol::DrawFinished,
};
LinkStage virtualCommandsTable7 = {
    &LinkProtocol::EnterError, &LinkProtocol::UpdateError, &LinkProtocol::SetupError,
    &LinkProtocol::PollError, &LinkProtocol::DrawError,
};
#else
struct VirtualCommands {
    virtual s32 slot08();
    virtual s32 slot0C();
    virtual s32 slot10();
    virtual s32 slot14();
    virtual s32 slot18();
    virtual s32 slot1C();
    virtual s32 slot20();
    virtual s32 slot24();
    virtual s32 slot28();
    virtual s32 slot2C();
    virtual s32 slot30();
    virtual s32 slot34();
    virtual s32 slot38();
    virtual s32 slot3C();
    virtual s32 slot40();
    virtual s32 slot44();
    virtual s32 slot48();
    virtual s32 slot4C();
    virtual s32 slot50();
    virtual s32 slot54();
    virtual s32 slot58();
    virtual s32 slot5C();
    virtual s32 slot60();
    virtual s32 slot64();
    virtual s32 slot68();
    virtual s32 slot6C();
    virtual s32 slot70();
    virtual s32 slot74();
    virtual s32 slot78();
    virtual s32 slot7C();
    virtual s32 slot80();
    virtual s32 slot84();
    virtual s32 slot88();
    virtual s32 slot8C();
    virtual s32 slot90();
    virtual s32 slot94();
    virtual s32 slot98();
    virtual s32 slot9C();
    virtual s32 slotA0();
    virtual s32 slotA4();
    virtual s32 slotA8();
    virtual s32 slotAC();
    virtual s32 slotB0();
    virtual s32 slotB4();
    virtual s32 slotB8();
    virtual s32 slotBC();
    virtual s32 slotC0();
    virtual s32 slotC4();
    virtual s32 slotC8();
    virtual s32 slotCC();
    virtual s32 slotD0();
    virtual s32 slotD4();
    virtual s32 slotD8();
    virtual s32 slotDC();
    virtual s32 slotE0();
    virtual s32 slotE4();
    virtual s32 slotE8();
    virtual s32 slotEC();
    virtual s32 slotF0();
    virtual s32 slotF4();
    virtual s32 slotF8();
    virtual s32 slotFC();
    virtual s32 slot100();
};

typedef s32 (VirtualCommands::*Command)();

Command virtualCommandsTable0[] = {
    &VirtualCommands::slot64, &VirtualCommands::slot68, &VirtualCommands::slot6C, &VirtualCommands::slot70, &VirtualCommands::slot74,
};

Command virtualCommandsTable1[] = {
    &VirtualCommands::slot78, &VirtualCommands::slot7C, &VirtualCommands::slot80, &VirtualCommands::slot84, &VirtualCommands::slot88,
};

Command virtualCommandsTable2[] = {
    &VirtualCommands::slot8C, &VirtualCommands::slot90, &VirtualCommands::slot94, &VirtualCommands::slot98, &VirtualCommands::slot9C,
};

Command virtualCommandsTable3[] = {
    &VirtualCommands::slotA0, &VirtualCommands::slotA4, &VirtualCommands::slotA8, &VirtualCommands::slotAC, &VirtualCommands::slotB0,
};

Command virtualCommandsTable4[] = {
    &VirtualCommands::slotB4, &VirtualCommands::slotB8, &VirtualCommands::slotBC, &VirtualCommands::slotC0, &VirtualCommands::slotC4,
};

Command virtualCommandsTable5[] = {
    &VirtualCommands::slotC8, &VirtualCommands::slotCC, &VirtualCommands::slotD0, &VirtualCommands::slotD4, &VirtualCommands::slotD8,
};

Command virtualCommandsTable6[] = {
    &VirtualCommands::slotDC, &VirtualCommands::slotE0, &VirtualCommands::slotE4, &VirtualCommands::slotE8, &VirtualCommands::slotEC,
};

Command virtualCommandsTable7[] = {
    &VirtualCommands::slotF0, &VirtualCommands::slotF4, &VirtualCommands::slotF8, &VirtualCommands::slotFC, &VirtualCommands::slot100,
};
#endif
