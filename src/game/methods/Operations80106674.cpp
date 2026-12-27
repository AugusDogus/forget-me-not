#include "game/Field.h"

#ifdef AWL_HOST
#include "game/QuantityMenu.h"
#else
struct QuantityMenu;

struct QuantityState {
    s32 kind;

    virtual ~QuantityState() = 0;
    virtual void Update();
    virtual void Draw();
    virtual bool Open(s32 value, s32 maximum, s32 minimum, s8 cancel, f32 x, f32 y);

    QuantityMenu* menu;
};

#endif

static inline QuantityState& CurrentQuantityState(QuantityMenu* menu) {
#ifdef AWL_HOST
    return *menu->State();
#else
    return Field<QuantityState>(menu, 0x50);
#endif
}

extern "C" {
bool TryOpenQuantityMenu(QuantityMenu* menu, s32 value, s32 maximum, s32 minimum, s8 cancel,
                         f32 x, f32 y) {
    return CurrentQuantityState(menu).Open(value, maximum, minimum, cancel, x, y);
}

void UpdateQuantityMenu(QuantityMenu* menu) {
    CurrentQuantityState(menu).Update();
}

void DrawQuantityMenu(QuantityMenu* menu) {
    CurrentQuantityState(menu).Draw();
}
}
