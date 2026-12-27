#include "dolphin/gx/GXStruct.h"
#include "game/Field.h"
#include "game/Message.h"
#include "game/Directions.h"

extern "C" {
extern GXColor mapWaterColor;

void SetMapWaterColor(void*, GXColor color) {
    mapWaterColor = color;
}
}

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/TextBuffer.h"
#else
struct MessageBuffer {
    void* vtable;
    u32 capacity;
    u8* data;
};

typedef void (*MessageCallback)(u32);
#endif

extern "C" {
const u8* GetMessageText(void*, u32, u32);
void ResetMessageFormat(void*);
u32 MeasureFormattedMessageBytes(void*, const u8*);
u8* FormatMessageIntoBuffer(void*, u8*, const u8*);
#ifndef AWL_HOST
u8* GetTextBufferData(const MessageBuffer*);
void ConstructSizedTemporaryTextBuffer(MessageBuffer*, u32);
void DestroyTemporaryTextBuffer(MessageBuffer*, s16);
#endif
void StartMessagePlayback(void*, const u8*, MessageCallback, u8, f32);
extern void* gMessageBank;

#ifdef AWL_HOST
void FormatAndStartDialogueMessage(ConversationWindow* self, u32 group, u32 index, s32 option,
                                    MessageCallback callback, u8 flags) {
    DialogContents& dialog = self->dialog;
    const u8* message = GetMessageText(gMessageBank, static_cast<u8>(group), index);
    if (option >= 0) {
        dialog.formatter.field64 = option;
    }
    TemporaryTextBuffer buffer(MeasureFormattedMessageBytes(&dialog.formatter, message));
    u8* text = FormatMessageIntoBuffer(&dialog.formatter, buffer.data, message);
    StartMessagePlayback(&dialog.playback, text, callback, flags, dialog.y);
    ResetMessageFormat(&dialog.formatter);
}
#else
void FormatAndStartDialogueMessage(u8* self, u32 group, u32 index, s32 option, MessageCallback callback, u8 flags) {
    u8 bank = group;
    const u8* message = GetMessageText(gMessageBank, bank, index);
    if (option >= 0) {
        Field<s32>(self, 0xC8) = option;
    }
    MessageBuffer buffer;
    ConstructSizedTemporaryTextBuffer(&buffer, MeasureFormattedMessageBytes(self + 0x64, message));
    u8* text = FormatMessageIntoBuffer(self + 0x64, GetTextBufferData(&buffer), message);
    StartMessagePlayback(self + 0xCC, text, callback, flags, Field<f32>(self, 0x54));
    DestroyTemporaryTextBuffer(&buffer, -1);
    ResetMessageFormat(self + 0x64);
}
#endif
}

struct MessagePlayer;
typedef bool (MessagePlayer::*MessageHandler)();

extern "C" bool UpdateMessagePlayback(MessagePlayer* self) {
#ifdef AWL_HOST
    return (self->*self->state)();
#else
    return (self->*Field<MessageHandler>(self, 0x23C))();
#endif
}

extern "C" bool InvokeMessagePlaybackCallback(Message* self, const u8* token) {
#ifdef AWL_HOST
    if (self->Unhandled(token)) {
        return true;
    }
    MessagePlayer* playback = static_cast<MessagePlayer*>(self);
    if (playback->callback) {
        playback->callback(self->Argument(token, 0));
    }
    return false;
#else
    typedef void (*Callback)(u32);

    if (!self->Unhandled(token)) {
        if (Field<Callback>(self, 0xEC)) {
            u32 argument = self->Argument(token, 0);
            Field<Callback>(self, 0xEC)(argument);
        }
        return false;
    }
    return true;
#endif
}

#ifdef AWL_HOST

extern "C" {
void ClearTextBuffer(MenuLine*);
void UpdateAgcWindowTransition(MenuFrame*);

void UpdateChoiceMenu(ChoiceMenu* menu) {
    menu->state->update(menu);
}

void DrawChoiceMenu(ChoiceMenu* menu) {
    menu->state->draw(menu);
}

void UpdateChoiceMenuClosing(ChoiceMenu* menu) {
    UpdateAgcWindowTransition(menu->panel);
    if (menu->panel->state == MenuFrame::Closed) {
        ClearTextBuffer(&menu->text);
        menu->state = choiceMenuStateHandlers;
    }
}
}
#else
struct MessageWindow;
typedef void (MessageWindow::*WindowHandler)();

extern "C" {
void UpdateChoiceMenu(MessageWindow* self) {
    WindowHandler* handlers = Field<WindowHandler*>(self, 0x34);
    (self->*handlers[0])();
}

void DrawChoiceMenu(MessageWindow* self) {
    WindowHandler* handlers = Field<WindowHandler*>(self, 0x34);
    (self->*handlers[1])();
}

void ClearTextBuffer(void*);
void UpdateAgcWindowTransition(void*);
extern u8 choiceMenuStateHandlers[];

void UpdateChoiceMenuClosing(u8* self) {
    UpdateAgcWindowTransition(Field<void*>(self, 0x1C));
    if (Field<s32>(Field<void*>(self, 0x1C), 0x20) == 3) {
        ClearTextBuffer(self + 0x10);
        Field<void*>(self, 0x34) = choiceMenuStateHandlers;
    }
}
}
#endif

#ifndef AWL_HOST
struct CameraState {
    Vec eye;
    const Vec* target;
    Vec center;
    Vec offset;
    f32 distance;
    f32 pitch;
    f32 yaw;
    u8 reserved[8];
    bool changed;

    void Detach() {
        if (target != &center) {
            PSVECAdd(target, &offset, &center);
            target = &center;
            offset = origin;
        }
    }
};

extern "C" {
void RecomputeOrbitCameraEye(CameraState*);
void RecomputeOrbitCameraCenter(CameraState*);
void RecomputeCameraOrbit(CameraState*);

void SetOrbitCameraCenter(CameraState* self, const Vec& target) {
    RecomputeOrbitCameraEye(self);
    self->Detach();
    self->center = target;
    RecomputeCameraOrbit(self);
}

void SetOrbitCameraAnglesFromEye(CameraState* self, f32 pitch, f32 yaw) {
    RecomputeOrbitCameraEye(self);
    self->Detach();
    self->pitch = pitch;
    self->yaw = yaw;
    RecomputeOrbitCameraCenter(self);
}

void TranslateOrbitCameraVertically(CameraState* self, f32 delta) {
    RecomputeOrbitCameraEye(self);
    self->Detach();
    RecomputeCameraOrbit(self);
    self->center.y += delta;
    self->eye.y += delta;
    self->changed = true;
}
}
#endif
