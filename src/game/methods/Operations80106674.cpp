#include "game/Field.h"

struct QuantityMenu;

struct QuantityState {
    s32 kind;

    virtual ~QuantityState() = 0;
    virtual void Update();
    virtual void Draw();
    virtual bool Open(s32 value, s32 maximum, s32 minimum, s8 cancel, f32 x, f32 y);

    QuantityMenu* menu;
};

extern "C" {
bool TryOpenQuantityMenu(QuantityMenu* menu, s32 value, s32 maximum, s32 minimum, s8 cancel,
                         f32 x, f32 y) {
    return Field<QuantityState>(menu, 0x50).Open(value, maximum, minimum, cancel, x, y);
}

void UpdateQuantityMenu(QuantityMenu* menu) {
    Field<QuantityState>(menu, 0x50).Update();
}

void DrawQuantityMenu(QuantityMenu* menu) {
    Field<QuantityState>(menu, 0x50).Draw();
}
}
