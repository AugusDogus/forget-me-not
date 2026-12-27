#include "game/Field.h"

struct BoardSprite;

struct BoardKey {
    u16 root, group;
    bool animated;
};

extern "C" {
void ConstructBoardSprite(BoardSprite*, const BoardKey*, f32);
extern BoardKey lbl_1_data_1764;
extern BoardKey lbl_1_data_176C;
extern BoardKey boardOverlayKeys[];

BoardSprite* ConstructBoardOverlay(BoardSprite* overlay) {
    ConstructBoardSprite(overlay, boardOverlayKeys, 480.0f);
    return overlay;
}

BoardSprite* ConstructBoardPanel(BoardSprite* panel) {
    ConstructBoardSprite(panel, &lbl_1_data_176C, 512.0f);
    return panel;
}

BoardSprite* ConstructBoardBackdrop(BoardSprite* backdrop) {
    ConstructBoardSprite(backdrop, &lbl_1_data_1764, 1023.0f);
    return backdrop;
}
}
