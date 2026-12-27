#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Task.h"

struct EventManager;
struct EventInterpreter;
struct PartnerAffection;

enum PartnerAffectionOffset {
    SepiliaAffection = 0x14AF0,
    MuumuuAffection = 0x14B10,
    NamiAffection = 0x14B30
};

extern "C" {
extern EventManager* gEventManager;
extern void* gSaveGame;
extern const s32 lbl_80251D40[4];
extern s32 residentDialogueEventId;

void ResetEventScene(EventInterpreter* script);
bool TryStartEventById(EventManager* manager, s32 event, s32 first, s32 second);
void AdjustPartnerAffection(PartnerAffection*, s8 delta);
bool HasHighPartnerAffection(const PartnerAffection*);
s32 ChangeResidentValue(ResidentSave*, s32, s32 delta);
}

static inline u8 EventFlag(u32 bit) {
    return Field<PackedArray>(gSaveGame, 0x1213C).Get(bit) ? 1 : 0;
}

static inline void SetFlag(s32 offset, u32 bit) {
    Field<PriorityMask>(gSaveGame, offset)[bit].Set();
}

static inline s32 SelectedPartner() {
    return lbl_80251D40[Field<s32>(gSaveGame, 0x122A0)];
}

static inline void StartEvent(s32 event) {
    ResetEventScene(&Field<EventInterpreter>(gEventManager, 0x60));
    TryStartEventById(gEventManager, event, 0, 0);
}

static inline void LoseAffection(s32 actor, PartnerAffectionOffset affection) {
    AdjustPartnerAffection(&Field<PartnerAffection>(gSaveGame, affection), -10);
    ChangeResidentValue(SavedResident(gSaveGame, actor), 0, -10);
}

static inline s32 PartnerDialogue(s32* bank, s32* message, s32 actor, s32 dialogueBank,
                                  PartnerAffectionOffset affection, s32 declinedFlag,
                                  s32 firstReply, s32 event) {
    *bank = dialogueBank;
    *message = -1;
    if (EventFlag(declinedFlag)) {
        LoseAffection(actor, affection);
        *message = firstReply;
    } else if (EventFlag(declinedFlag + 3)) {
        LoseAffection(actor, affection);
        *message = firstReply + 1;
    } else if (SelectedPartner() == actor) {
        if (actor == 4) {
            StartEvent(event);
            return -1;
        }
        *message = 0;
        residentDialogueEventId = event;
    } else {
        *message = 1;
    }
    return 948;
}

static inline void AcceptPartner(s32* message, s32 response, PartnerAffectionOffset affection,
                                 s32 event, s32 acceptedFlag, s32 extraFlag) {
    if (HasHighPartnerAffection(&Field<PartnerAffection>(gSaveGame, affection))) {
        StartEvent(event);
    } else {
        SetFlag(affection, 6);
        SetFlag(0x1213C, acceptedFlag);
        if (extraFlag) {
            SetFlag(affection, 1);
            SetFlag(0x1213C, extraFlag);
        }
        *message = response;
    }
}

static inline void DeclinePartner(s32* message, PartnerAffectionOffset affection,
                                  s32 declinedFlag, s32 checkFlag) {
    if (checkFlag) {
        *message = -1;
        if (EventFlag(checkFlag)) {
            if (SelectedPartner() == -1) {
                *message = 4;
            } else {
                *message = 2;
            }
        } else {
            *message = 3;
        }
    } else {
        *message = 2;
    }
    SetFlag(affection, 5);
    SetFlag(0x1213C, declinedFlag);
}

extern "C" s32 SelectSepiliaProposalDialogue(s32* bank, s32* message) {
    return PartnerDialogue(bank, message, 2, 31, SepiliaAffection, 32, 7, 28);
}

extern "C" void AcceptSepiliaProposal(s32* bank, s32* message) {
    *bank = 31;
    *message = -1;
    if (SelectedPartner() == -1) {
        AcceptPartner(message, 6, SepiliaAffection, 28, 35, 297);
    } else {
        AcceptPartner(message, 5, SepiliaAffection, 28, 35, 297);
    }
}

extern "C" void DeclineSepiliaProposal(s32* bank, s32* message) {
    *bank = 31;
    DeclinePartner(message, SepiliaAffection, 32, 294);
}

extern "C" s32 SelectMuumuuProposalDialogue(s32* bank, s32* message) {
    return PartnerDialogue(bank, message, 3, 22, MuumuuAffection, 31, 6, 20);
}

extern "C" void AcceptMuumuuProposal(s32* bank, s32* message) {
    *bank = 22;
    *message = -1;
    if (SelectedPartner() == -1) {
        AcceptPartner(message, 6, MuumuuAffection, 20, 34, 0);
    } else {
        AcceptPartner(message, 5, MuumuuAffection, 20, 34, 0);
    }
}

extern "C" void DeclineMuumuuProposal(s32* bank, s32* message) {
    *bank = 22;
    DeclinePartner(message, MuumuuAffection, 31, 293);
}

extern "C" s32 SelectNamiProposalDialogue(s32* bank, s32* message) {
    return PartnerDialogue(bank, message, 4, 23, NamiAffection, 30, 5, 12);
}

extern "C" void AcceptNamiProposal(s32* bank, s32* message) {
    *bank = 23;
    *message = -1;
    if (SelectedPartner() == -1) {
        AcceptPartner(message, 4, NamiAffection, 12, 33, 295);
    } else {
        AcceptPartner(message, 3, NamiAffection, 12, 33, 295);
    }
}

extern "C" void DeclineNamiProposal(s32* bank, s32* message) {
    *bank = 23;
    DeclinePartner(message, NamiAffection, 30, 0);
}
