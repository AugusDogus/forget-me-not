#include "dolphin/gx/GXGet.h"
#include "dolphin/gx/GXTransform.h"
#include "dolphin/mtx.h"
#include "game/Message.h"
#include "game/RoomActors.h"
#include "game/MenuRenderer.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#else
struct ConversationWindow {
    u8 reserved[0x58];
    s32 kind;
    u8* panel;
    s32 id;
    u8 fields64[0x314 - 0x64];
    u8 embeddedPanel;
};

struct WindowPoint {
    f32 x;
    f32 y;
};

struct ChoiceWindow {
    u8 fields[0x20];
};

struct DialogMarker {
    virtual void Draw();
    virtual void Move(const WindowPoint& point);
};

struct MessagePlayer;
typedef bool (MessagePlayer::*MessageState)();

struct MessagePlayer : Message {
    ConversationWindow* window;
    u8 buffer[0xC];
    const u8* start;
    const u8* cursor;
    u32 visible;
    u32 pageLength;
    u32 nextTick;
    u32 interval;
    u8 flags;
    u8 reserved[3];
    f32 x;
    f32 y;
    f32 width;
    f32 height;
    f32 scroll;
    DialogMarker marker;
    u8 fields50[0xEC - 0x50];
    void (*callback)(u32);
    ChoiceWindow menu;
    u8 fields110[0x23C - 0x110];
    MessageState state;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern MessageState messagePlaybackHandlers[];
extern void* gEventManager;
void* FindDialogueSpeakerActor(void*, s32);
bool CanAnimateResidentDialogue(RoomActors*, s32);
s32 GetResidentActionState(RoomActors*, s32);
s32 GetResidentExpression(RoomActors*, s32);
void PlayResidentVisualMotion(void*, s32, s32, s32, s32, s32);
void PlayActorStateMotion(void*, s32, s32, s32, s32);
void SetActorDisplaySpeaking(void*, s32);
#endif
void DrawChoiceMenu(ChoiceWindow*);
s32 DrawOutlinedText(MenuRenderer*, const u8*, u32 maxCount, u32 maxLines, u32 columns);
void BeginAgcDrawPass();
void EndAgcDrawPass();
void GXGetViewportv(f32*);
void GXProject(f32 x, f32 y, f32 z, const Mtx matrix, const f32* projection, const f32* viewport,
               f32* sx, f32* sy, f32* sz);
}

#ifndef AWL_HOST
static inline void UpdateSpeaker(ConversationWindow* window, bool speaking) {
    if (window->id != -1) {
        void* actor = FindDialogueSpeakerActor(gEventManager, window->id);
        if (RoomActors::Slot(window->id) != 0) {
            RoomActors* const actors = roomActors;
            if (CanAnimateResidentDialogue(actors, window->id) && actor) {
                PlayResidentVisualMotion(actor, window->id, speaking ? 5 : 0, GetResidentExpression(actors, window->id), 0,
                            GetResidentActionState(actors, window->id));
                SetActorDisplaySpeaking(actor, speaking);
            }
        } else if (actor) {
            PlayActorStateMotion(actor, window->id, speaking ? 5 : 0, 0, 0);
            SetActorDisplaySpeaking(actor, speaking);
        }
    }
}

static inline void ChangeState(MessagePlayer* self, s32 state) {
    UpdateSpeaker(self->window, state == 0);
    self->state = messagePlaybackHandlers[state];
}

static inline s32 WindowMode(ConversationWindow* window) {
    return window->panel != &window->embeddedPanel ? 1 : 0;
}
#else
static inline void ChangeState(MessagePlayer* self, s32 state) {
    EnterMessageState(self, state);
}

static inline s32 WindowMode(ConversationWindow* window) {
    return window->dialog.panel != &window->dialog.standard ? 1 : 0;
}
#endif

struct ScissorRegion {
    u32 left, top, width, height;
};

static inline void ProjectScissor(MessagePlayer* self, const ScissorRegion& clip, Mtx matrix,
                                  f32* projection, f32* viewport) {
    f32 z, y, x;
    GXProject(self->x - 2.0f, self->y - 2.0f, 0.0f, matrix, projection, viewport, &x, &y, &z);

    u32 left = clip.left;
    u32 height = clip.height;
    u32 width = clip.width;
    u32 top = clip.top;
    u32 projectedHeight = 2.0f + (y + self->height);
    u32 projectedWidth = 2.0f + (x + self->width);
    u32 projectedY = y;
    u32 projectedX = x;

    u32 x0 = projectedX;
    if (x0 < left) {
        x0 = left;
    }
    u32 y0 = projectedY;
    if (y0 < top) {
        y0 = top;
    }
    u32 x1 = projectedX + projectedWidth;
    if (x1 > left + width) {
        x1 = left + width;
    }
    u32 y1 = projectedY + projectedHeight;
    if (y1 > top + height) {
        y1 = top + height;
    }
    GXSetScissor(x0, y0, x1 - x0, y1 - y0);
}

extern "C" void DrawMessagePlayback(MessagePlayer* self, u32 color, u32 shadow) {
    MenuRenderer renderer(0, self->x, self->y - self->scroll, 0.4f, 8.0f, color, shadow);
    Mtx matrix;
    f32 projection[7];
    f32 viewport[6];
    ScissorRegion clip;
    if (self->state == messagePlaybackHandlers[3]) {
        DrawChoiceMenu(&self->menu);
    }

    GXGetScissor(&clip.left, &clip.top, &clip.width, &clip.height);
    GXGetProjectionv(projection);
    GXGetViewportv(viewport);
    PSMTXIdentity(matrix);
    ProjectScissor(self, clip, matrix, projection, viewport);
    if (self->visible && DrawOutlinedText(&renderer, self->start, self->visible, 3, 21) == 2) {
        ChangeState(self, 1);
    }
    GXSetScissor(clip.left, clip.top, clip.width, clip.height);

    if (self->state == messagePlaybackHandlers[2]) {
        WindowPoint position;
        if (WindowMode(self->window) == 1) {
            WindowPoint point = {};
            point.x = self->x + (self->width - 24.0f);
            point.y = self->y + (self->height - 24.0f);
            position.x = point.x;
            position.y = point.y;
        } else {
            f32 x = renderer.cursor.x;
            f32 y = renderer.cursor.y;
            if (renderer.cursor.x == self->x) {
                x = 504.0f + self->x;
                y -= 24.0f;
            }
            WindowPoint point = {};
            point.x = 12.0f + x;
            point.y = 12.0f + y;
            position.x = point.x;
            position.y = point.y;
        }
        self->marker.Move(position);
        BeginAgcDrawPass();
        self->marker.Draw();
        EndAgcDrawPass();
    }
}
