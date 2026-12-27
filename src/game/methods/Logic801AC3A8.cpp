#include "game/LinkProtocol.h"
#include "game/Memory.h"
#include "game/Task.h"

struct LinkPacket {
    u8* outgoing;
    u8* incoming;
    u8 header[12];
    LinkSource* source;

    LinkPacket(LinkSource*);
    ~LinkPacket();
};

extern "C" {
void UpdateLinkBonusFlags();
void PackOutgoingLinkData(LinkPacket*);
u32 GetLocalLinkGameCode(LinkPacket*);
u32 GetFirstRemoteLinkGameCode(LinkPacket*);
u32 GetSecondRemoteLinkGameCode(LinkPacket*);
u8* GetLinkPacketHeader(LinkPacket*);
u8* GetOutgoingLinkBuffer(LinkPacket*);
s32 GetOutgoingLinkSize(LinkPacket*);
u8* GetIncomingLinkBuffer(LinkPacket*);
s32 GetIncomingLinkSize(LinkPacket*);
}

struct LinkManager : Task {
    LinkSource* source;
    LinkPacket* packet;
    LinkInterface* link;
    bool finished;
    s32 result;
    s32 rank;
    s32 field64;
    s32 field68;

    LinkManager();
    virtual ~LinkManager();
    virtual s32 BeginUpdate(u32 events);
};

LinkManager::LinkManager() {
    source = new ("LinkManager.cpp", 250) LinkSource;
    packet = new ("LinkManager.cpp", 253) LinkPacket(source);
    link = new ("LinkManager.cpp", 257) GameLink;
    UpdateLinkBonusFlags();
    PackOutgoingLinkData(packet);
    link->Start(GetLocalLinkGameCode(packet), GetFirstRemoteLinkGameCode(packet), GetSecondRemoteLinkGameCode(packet), GetLinkPacketHeader(packet),
                GetOutgoingLinkBuffer(packet), GetOutgoingLinkSize(packet), GetIncomingLinkBuffer(packet), GetIncomingLinkSize(packet));
    finished = false;
}

LinkManager::~LinkManager() {
    // The manager releases the interface storage without calling the protocol destructor.
    ::operator delete(link);
    delete source;
    delete packet;
}
