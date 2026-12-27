#include "game/Field.h"
#include "dolphin/types.h"
#include "game/Agc.h"

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"

extern "C" {
extern const u32 labelRed;
BoardKey boardOverlayKeys[4] = {
    {0, 28, false}, {0, 29, false}, {0, 30, false}, {0, 31, false},
};

void SetBoardCursorPosition(BoardPlay* self, const BoardCursorPosition* point) {
    self->cursor.group.position.x = self->cursor.animation.position.x = point->x;
    self->cursor.group.position.y = self->cursor.animation.position.y = point->y;
}

void SetBoardPlayerTime(BoardPlay* self, bool first, u8 value) {
    const s32 player = first ? 0 : 1;
    self->score.seconds[player] = value;
    if (value < 10) self->score.color[player] = labelRed;
}

u8 GetBoardPlayerTime(const BoardPlay* self, bool first) {
    return self->score.seconds[first ? 0 : 1];
}

u8 GetBoardPlayerScore(const BoardPlay* self, bool first) {
    return self->score.points[first ? 0 : 1];
}

void ShowBoardStartOverlay(BoardPlay* self) { self->ShowOverlay(1); }
void ShowBoardTimeoutOverlay(BoardPlay* self) { self->ShowOverlay(2); }
void ShowBoardCompletionOverlay(BoardPlay* self) { self->ShowOverlay(3); }
}

void BoardPlay::ShowOverlay(u32 index) {
    overlay.key = &boardOverlayKeys[index];
    overlay.group.Select(overlay.key->root, overlay.key->group);
    overlay.animation.Select(overlay.key->root);
    overlay.enabled = true;
    timer = 0;
}
#else
static inline void SetPosition(f32* out, f32 x, f32 y) {
    out[0] = x;
    out[1] = y;
}

extern "C" void SetBoardCursorPosition(void* self, const f32* position) {
    SetPosition(&Field<f32>(self, 0x2E4), position[0], position[1]);
    SetPosition(&Field<f32>(self, 0x328), position[0], position[1]);
}

struct ScoreDisplay {
    u8 data[0x2D0];
    u32 colors[2];
    u8 previous[2];
    u8 current[2];
};

extern "C" {
extern const u32 labelRed;

void SetBoardPlayerTime(ScoreDisplay* self, u8 first, u8 value) {
    self->current[first ? 0 : 1] = value;
    if (value < 10) {
        self->colors[first ? 0 : 1] = labelRed;
    }
}

u8 GetBoardPlayerTime(const ScoreDisplay* self, u8 first) {
    s32 index = first ? 0 : 1;
    return self->current[index];
}

u8 GetBoardPlayerScore(const ScoreDisplay* self, u8 first) {
    s32 index = first ? 0 : 1;
    return self->previous[index];
}
}

struct AnimationSelection {
    u16 root;
    u16 group;
    u16 frame;
};

extern "C" {
AnimationSelection boardOverlayKeys[4] = {
    {0, 28, 0}, {0, 29, 0}, {0, 30, 0}, {0, 31, 0},
};

static inline void SelectAnimation(void* self, AnimationSelection* selection) {
    Field<AnimationSelection*>(self, 0x8F48) = selection;
    Field<AgcGroup>(self, 0x8EBC).Select(selection->root, selection->group);
    Field<AgcAnimation>(self, 0x8F00).Select(selection->root);
    Field<bool>(self, 0x8F50) = true;
    Field<s32>(self, 0x58) = 0;
}

void ShowBoardStartOverlay(void* self) {
    SelectAnimation(self, &boardOverlayKeys[1]);
}

void ShowBoardTimeoutOverlay(void* self) {
    SelectAnimation(self, &boardOverlayKeys[2]);
}

void ShowBoardCompletionOverlay(void* self) {
    SelectAnimation(self, &boardOverlayKeys[3]);
}
}
#endif
