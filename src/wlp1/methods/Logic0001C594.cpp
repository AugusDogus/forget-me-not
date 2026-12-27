#include "game/OrderSlots.h"
#include "game/Directions.h"
#include "game/FrameSelection.h"

extern "C" {
extern IconOrigin orderIconPositions[5];
extern u32 consoleAgcNodeVtable[];
extern u32 consoleStorageElementVtable[];
extern u32 agcFrameVtable[];
extern const Vec unitScaleVector;
}

void SelectFrame_Wlp1_1FC28(AgcFrameSlot*, u32);

struct IconFrame {
    u32* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    IconFrame(Agc* agc, const Vec& start)
        : table(consoleAgcNodeVtable), resource(agc), position(start), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = 0;
        table = agcFrameVtable;
    }

    ~IconFrame() {
        table = agcFrameVtable;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }
};

extern "C" void InitializeOrderSlotOrigins(Agc* resource) {
    IconFrame slot(resource, origin);
    for (s32 i = 0; i < 5; ++i) {
        SelectFrame_Wlp1_1FC28(reinterpret_cast<AgcFrameSlot*>(&slot), i + 1);
        orderIconPositions[i].x = slot.frame->x;
        orderIconPositions[i].y = slot.frame->y;
        orderIconPositions[i].y = 0.0f;
    }
}

static inline void PositionBackground(InventorySlot* self, IconOrigin& origin) {
    IconOrigin pos;
    origin.x = 0.0f;
    self->origin.x = origin.x + orderIconPositions[0].x;
    self->origin.y = origin.y;
    pos.x = origin.x + orderIconPositions[0].x;
    pos.y = origin.y + orderIconPositions[0].y;
    self->background.SetPosition(pos);
    pos.x = origin.x + orderIconPositions[1].x;
    pos.y = origin.y + orderIconPositions[1].y;
    self->overlay.SetPosition(pos);
    pos.x = 80.0f + (origin.x + orderIconPositions[4].x);
    pos.y = -4.0f + (origin.y + orderIconPositions[4].y);
    self->caption.SetPosition(pos);
}

void InventorySlot::SetPosition(IconOrigin& origin) {
    PositionBackground(this, origin);
}

void ItemPriceSlot::SetPosition(IconOrigin& origin) {
    IconOrigin pos;
    origin.x = 0.0f;
    pos.x = origin.x + orderIconPositions[2].x;
    pos.y = origin.y + orderIconPositions[2].y;
    picture.SetPosition(pos);
    pos.x = 16.0f + (origin.x + orderIconPositions[3].x);
    pos.y = origin.y + orderIconPositions[3].y;
    badge.SetPosition(pos);
    pos.x = origin.x + orderIconPositions[4].x;
    pos.y = -16.0f + (origin.y + orderIconPositions[4].y);
    price.SetPosition(pos);
    PositionBackground(this, origin);
}

void NamedPriceSlot::SetPosition(IconOrigin& origin) {
    IconOrigin pos;
    origin.x = 0.0f;
    pos.x = origin.x + orderIconPositions[2].x;
    pos.y = origin.y + orderIconPositions[2].y;
    picture.SetPosition(pos);
    pos.x = origin.x + orderIconPositions[3].x;
    pos.y = -8.0f + (origin.y + orderIconPositions[3].y);
    name.SetPosition(pos);
    pos.x = origin.x + orderIconPositions[4].x;
    pos.y = -16.0f + (origin.y + orderIconPositions[4].y);
    price.SetPosition(pos);
    PositionBackground(this, origin);
}

ItemPriceSlot::~ItemPriceSlot() {}

NamedPriceSlot::~NamedPriceSlot() {}
