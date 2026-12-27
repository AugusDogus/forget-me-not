#include "game/LinkManager.h"
#include "game/Memory.h"

extern "C" {
void UpdateLinkBonusFlags();
void PackOutgoingLinkData(LinkPacket*);
#ifdef AWL_HOST
u32 GetLocalLinkGameCode();
u32 GetFirstRemoteLinkGameCode();
u32 GetSecondRemoteLinkGameCode();
s32 GetOutgoingLinkSize();
s32 GetIncomingLinkSize();
#else
u32 GetLocalLinkGameCode(LinkPacket*);
u32 GetFirstRemoteLinkGameCode(LinkPacket*);
u32 GetSecondRemoteLinkGameCode(LinkPacket*);
u8* GetLinkPacketHeader(LinkPacket*);
u8* GetOutgoingLinkBuffer(LinkPacket*);
s32 GetOutgoingLinkSize(LinkPacket*);
u8* GetIncomingLinkBuffer(LinkPacket*);
s32 GetIncomingLinkSize(LinkPacket*);
#endif
}

LinkManager::LinkManager() {
    source = new ("LinkManager.cpp", 250) LinkSource;
    packet = new ("LinkManager.cpp", 253) LinkPacket(source);
    link = new ("LinkManager.cpp", 257) GameLink;
    UpdateLinkBonusFlags();
    PackOutgoingLinkData(packet);
#ifdef AWL_HOST
    link->Start(GetLocalLinkGameCode(), GetFirstRemoteLinkGameCode(), GetSecondRemoteLinkGameCode(),
                packet->header, packet->outgoing, GetOutgoingLinkSize(), packet->incoming, GetIncomingLinkSize());
#else
    link->Start(GetLocalLinkGameCode(packet), GetFirstRemoteLinkGameCode(packet), GetSecondRemoteLinkGameCode(packet), GetLinkPacketHeader(packet),
                GetOutgoingLinkBuffer(packet), GetOutgoingLinkSize(packet), GetIncomingLinkBuffer(packet), GetIncomingLinkSize(packet));
#endif
    finished = false;
}

LinkManager::~LinkManager() {
#ifdef AWL_HOST
    delete link;
#else
    // The manager releases the interface storage without calling the protocol destructor.
    ::operator delete(link);
#endif
    delete source;
    delete packet;
}
