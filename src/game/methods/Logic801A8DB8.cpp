#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/LinkProtocol.h"
typedef LinkProtocol LinkFlow;

// Clang initializes the live tables directly. No CodeWarrior initializer
// copies precede them, and the linker can place each in its own section.
struct LinkStagePair {
    const LinkStage& live;
};
#else
struct LinkFlow;

struct LinkStage {
    void (LinkFlow::*enter)();
    void (LinkFlow::*update)(s32);
    void (LinkFlow::*setup)();
    s32 (LinkFlow::*poll)();
    void (LinkFlow::*draw)();
};

// Each five-command initializer is followed by its live copy.
struct LinkStagePair {
    LinkStage initial;
    LinkStage live;
};
#endif

struct LinkStages {
    LinkStagePair connect;
    LinkStagePair exchangeHeader;
    LinkStagePair checkReply;
    LinkStagePair confirm;
    LinkStagePair sendDecision;
    LinkStagePair exchangeData;
    LinkStagePair finished;
    LinkStagePair error;
};

#ifndef AWL_HOST
struct LinkHeader {
    u32 id;
    u32 peer;
    u32 response;
};

struct LinkFlow : VirtualSlots<0, 0x20> {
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

extern u32 __OSBusClock : 0x800000F8;
#endif

extern "C" {
s64 OSGetTime();
#ifdef AWL_HOST
extern LinkStage virtualCommandsTable0, virtualCommandsTable1, virtualCommandsTable2,
    virtualCommandsTable3, virtualCommandsTable4, virtualCommandsTable5,
    virtualCommandsTable6, virtualCommandsTable7;
static const LinkStages lbl_802DF268 = {
    {virtualCommandsTable0}, {virtualCommandsTable1}, {virtualCommandsTable2},
    {virtualCommandsTable3}, {virtualCommandsTable4}, {virtualCommandsTable5},
    {virtualCommandsTable6}, {virtualCommandsTable7},
};
#else
extern LinkStages lbl_802DF268;
#endif
extern LinkStage lbl_802DF2A4;
extern LinkStage lbl_802DF394;
extern LinkStage lbl_802DF574;
extern LinkStage lbl_802DF5EC;

void StartLinkProtocol(LinkFlow* self, s32 a, s32 b, s32 c, LinkHeader* header, const void* send,
                 u32 sendSize, void* receive, u32 receiveSize) {
    self->Configure(a, b, c);
    self->header = header;
    self->send = send;
    self->sendSize = sendSize;
    self->receive = receive;
    self->receiveSize = receiveSize;
    self->next = &lbl_802DF2A4;
    self->done = false;
}

void StepLinkProtocol(LinkFlow* self) {
    self->Update();
    if (self->next != NULL) {
        self->current = self->next;
        self->next = NULL;
        (self->*self->current->setup)();
        (self->*self->current->enter)();
    }
    s32 event = (self->*self->current->poll)();
    (self->*self->current->update)(event);
}

void DrawLinkProtocolStage(LinkFlow* self) {
    (self->*self->current->draw)();
}

void UpdateLinkConnectStage(LinkFlow* self, s32 event) {
    const LinkStages& stages = lbl_802DF268;
    if (event == 1) {
        self->Cancel();
    }
    if (self->IsReady()) {
        if (self->Failed()) {
            self->next = &stages.error.live;
        } else if (self->WasCancelled()) {
            self->result = 1;
            self->next = &stages.finished.live;
        } else {
            self->next = &stages.exchangeHeader.live;
        }
    }
}

void EnterLinkHeaderExchange(LinkFlow* self) {
    self->Transfer(self->header, 8, self->reply, sizeof(self->reply));
}

void UpdateLinkHeaderExchange(LinkFlow* self, s32 event) {
    if (self->IsReady()) {
        if (self->Failed()) {
            self->next = &lbl_802DF5EC;
        } else {
            self->next = &lbl_802DF394;
        }
    }
}

void EnterLinkReplyCheck(LinkFlow* self) {
    self->header->response = self->reply[0];
    if (self->CheckReply()) {
        self->Respond(0, 0);
    } else {
        self->Respond(1, 0);
    }
}

void UpdateLinkReplyCheck(LinkFlow* self, s32 event) {
    const LinkStages& stages = lbl_802DF268;
    if (self->IsReady()) {
        if (self->Failed()) {
            self->next = &stages.error.live;
        } else if (self->IsCompatible()) {
            if (self->NeedsConfirmation()) {
                self->next = &stages.confirm.live;
            } else {
                self->accepted = true;
                self->next = &stages.sendDecision.live;
            }
        } else {
            self->result = 3;
            self->next = &stages.finished.live;
        }
    }
}

void EnterLinkDecisionStage(LinkFlow* self) {
    if (self->accepted) {
        self->Respond(0, 1);
    } else {
        self->Respond(1, 1);
    }
}

void UpdateLinkDecisionStage(LinkFlow* self, s32 event) {
    const LinkStages& stages = lbl_802DF268;
    if (event == 1) {
        self->Cancel();
    }
    if (self->IsReady()) {
        if (self->Failed()) {
            self->next = &stages.error.live;
        } else if (self->WasCancelled()) {
            self->result = 1;
            self->next = &stages.finished.live;
        } else if (!self->accepted) {
            self->result = 1;
            self->next = &stages.finished.live;
        } else if (!self->PeerAccepted()) {
            self->result = 2;
            self->next = &stages.finished.live;
        } else {
            self->next = &stages.exchangeData.live;
        }
    }
}

void UpdateLinkDataExchange(LinkFlow* self, s32 event) {
    if (!self->started && (OSGetTime() - self->startTime) / ((__OSBusClock / 4) / 1000) >= 2000) {
        self->started = true;
        self->Transfer(self->send, self->sendSize, self->receive, self->receiveSize);
    }
    if (self->started && self->IsReady()) {
        if (self->Failed()) {
            self->next = &lbl_802DF5EC;
        } else {
            self->result = 0;
            self->next = &lbl_802DF574;
        }
    }
}
}
