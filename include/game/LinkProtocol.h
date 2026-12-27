#ifndef GAME_LINK_PROTOCOL_H
#define GAME_LINK_PROTOCOL_H

#include "dolphin/types.h"

struct LinkSource {
    virtual ~LinkSource();
    virtual u32 Id();
    virtual u32 PeerId();
    virtual const u8* Name();
    virtual const u8* Farm();
    virtual const u8* Pet();
    virtual const u8* Flags();
    virtual void SetId(u32);
    virtual void SetName(const u8*);
    virtual void SetFarm(const u8*);
    virtual void SetPet(const u8*);
    virtual const u8* PeerName();
    virtual const u8* PeerFarm();
    virtual const u8* PeerPet();
    virtual void SetFlag(u32, bool);
    virtual u32 Points();
    virtual void SetPoints(u32);
};

struct LinkInterface {
    virtual void Start(u32, u32, u32, u8*, u8*, s32, u8*, s32) = 0;
    virtual void Step() = 0;
    virtual void Draw() = 0;
    virtual bool Done() const = 0;
    virtual s32 Result() const = 0;
    virtual u32 PeerResponse() const = 0;

    virtual void Configure(s32, s32, s32) = 0;
    virtual void Update() = 0;
    virtual void Begin() = 0;
    virtual void End() = 0;
    virtual void Connect() = 0;
    virtual void Transfer(const void*, u32, void*, u32) = 0;
    virtual void Respond(s32, u8) = 0;
    virtual void Cancel() = 0;
    virtual bool IsReady() = 0;
    virtual bool WasCancelled() = 0;
    virtual bool Failed() = 0;
    virtual s32 Response() = 0;
    virtual bool CheckReply() = 0;
    virtual bool IsCompatible() = 0;
    virtual bool NeedsConfirmation() = 0;
    virtual bool PeerAccepted() = 0;
};

struct LinkStage;
struct LinkHeader {
    u32 id;
    u32 peer;
    u32 response;
};

struct LinkProtocol : LinkInterface {
    LinkProtocol();
    virtual ~LinkProtocol();
    void Start(u32, u32, u32, u8*, u8*, s32, u8*, s32);
    void Step();
    void Draw();
    bool Done() const;
    s32 Result() const;
    u32 PeerResponse() const;

    // The eight LinkStage command tables each select five consecutive virtual methods.
    virtual void EnterConnect();
    virtual void UpdateConnect(s32);
    virtual void SetupConnect();
    virtual s32 PollConnect();
    virtual void DrawConnect();

    virtual void EnterExchangeHeader();
    virtual void UpdateExchangeHeader(s32);
    virtual void SetupExchangeHeader();
    virtual s32 PollExchangeHeader();
    virtual void DrawExchangeHeader();

    virtual void EnterCheckReply();
    virtual void UpdateCheckReply(s32);
    virtual void SetupCheckReply();
    virtual s32 PollCheckReply();
    virtual void DrawCheckReply();

    virtual void EnterConfirm();
    virtual void UpdateConfirm(s32);
    virtual void SetupConfirm();
    virtual s32 PollConfirm();
    virtual void DrawConfirm();

    virtual void EnterSendDecision();
    virtual void UpdateSendDecision(s32);
    virtual void SetupSendDecision();
    virtual s32 PollSendDecision();
    virtual void DrawSendDecision();

    virtual void EnterExchangeData();
    virtual void UpdateExchangeData(s32);
    virtual void SetupExchangeData();
    virtual s32 PollExchangeData();
    virtual void DrawExchangeData();

    virtual void EnterFinished();
    virtual void UpdateFinished(s32);
    virtual void SetupFinished();
    virtual s32 PollFinished();
    virtual void DrawFinished();

    virtual void EnterError();
    virtual void UpdateError(s32);
    virtual void SetupError();
    virtual s32 PollError();
    virtual void DrawError();

    const LinkStage* current;
    const LinkStage* next;
    bool accepted;
    bool done;
    s32 result;
    LinkHeader* header;
    u32 reply[2];
    const void* send;
    u32 sendSize;
    void* receive;
    u32 receiveSize;
    bool started;
    s64 startTime;
};

#ifdef AWL_HOST
// The native ABI places two destructor entries before these virtual methods.
// Let the compiler select each slot from the actual protocol interface.
struct LinkStage {
    void (LinkProtocol::*enter)();
    void (LinkProtocol::*update)(s32);
    void (LinkProtocol::*setup)();
    s32 (LinkProtocol::*poll)();
    void (LinkProtocol::*draw)();
};
#endif

extern "C" void InitializeGbaLinkWorker();

struct CableLink : LinkProtocol {
    CableLink() {
        InitializeGbaLinkWorker();
    }

    virtual ~CableLink();
    void Configure(s32, s32, s32);
    void Update();
    void Begin();
    void End();
    void Connect();
    void Transfer(const void*, u32, void*, u32);
    void Respond(s32, u8);
    void Cancel();
    bool IsReady();
    bool WasCancelled();
    bool Failed();
    s32 Response();
    bool CheckReply();
    bool IsCompatible();
    bool NeedsConfirmation();
    bool PeerAccepted();
};

struct GameLink : CableLink {
    virtual ~GameLink();
    void SetupConnect();
    s32 PollConnect();
    void SetupExchangeHeader();
    s32 PollExchangeHeader();
    void SetupCheckReply();
    s32 PollCheckReply();
    void SetupConfirm();
    s32 PollConfirm();
    void SetupSendDecision();
    s32 PollSendDecision();
    void SetupExchangeData();
    s32 PollExchangeData();
    void SetupError();
    s32 PollError();

    bool shown;
    s64 dialogStart;
};

#endif
