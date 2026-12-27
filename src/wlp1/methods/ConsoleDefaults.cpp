#include <dolphin/gx/GXStruct.h>

namespace NameEntryScene {
struct Point {
    f32 x, y;
};
} // namespace NameEntryScene

struct IconOrigin {
    f32 x, y;
};

struct MenuSelection {
    s32 data[3];
};

extern "C" {
// Each menu supplies its own copies, in the order passed to the fade controller.
extern const GXColor opaqueBlack = {0, 0, 0, 255};
extern const GXColor transparentBlack = {0, 0, 0, 0};

extern const f32 cursorRate = 0.3f;
extern const f32 storageGridInset = 24.0f;
extern const f32 tabDepth = 900.0f;
extern const NameEntryScene::Point keyboardOrigin = {0.0f, 0.0f};
extern const IconOrigin inventoryOrigin = {0.0f, 0.0f};
extern const f32 modelPitch = -3.14159265f / 6.0f;
extern const f32 modelYaw = 3.14159265f / 12.0f;
extern const f32 seedModelSize = 96.0f;
#ifdef AWL_HOST
extern const f32 orderSlotDepth = 500.0f;
extern const f32 orderSlotRoll = 0.0f;
#endif
extern const MenuSelection recordsSelection = {{0, 0, 0}};

char fallbackMovie[] = "dreaming_normal.thp";
}
