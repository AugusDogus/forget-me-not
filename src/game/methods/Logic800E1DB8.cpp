#include "game/ConsoleItem.h"
#include "game/Memory.h"

void Overlay::SetPosition(const Point* point) {
    ConsoleIcon::SetPosition(point);
}

void Overlay::GetPosition(Point* point) {
    ConsoleIcon::GetPosition(point);
}

void Overlay::SetDepth(f32 z) {
    ConsoleIcon::SetDepth(z);
}

void Overlay::SetState(s32 state) {
    switch (state) {
    case 0:
        ConsoleIcon::Show(true);
        return;
    case 1:
        ConsoleIcon::Show(false);
        return;
    }
}

void ConsoleElement::SetState(s32) {}

bool ConsoleElement::Register(TaskManager*) { return false; }

DrawTask* ConsoleElement::FirstPass() { return NULL; }

DrawTask* ConsoleElement::FramePass() { return NULL; }

DrawTask* ConsoleElement::MarkerPass() { return NULL; }

DrawTask* ConsoleElement::TextPass() { return NULL; }

DrawTask* ConsoleElement::FourthPass() { return NULL; }

DrawTask* ConsoleElement::FifthPass() { return NULL; }

ItemDrawTask::~ItemDrawTask() {}

ConsoleItem::~ConsoleItem() {
    if (first) {
        delete first;
        first = NULL;
    }
    if (second) {
        delete second;
        second = NULL;
    }
}

static inline void SetVector(Vec& target, const Vec& value) {
    target.x = value.x;
    target.y = value.y;
    target.z = value.z;
}

extern "C" {
extern const u32 lbl_8034AD18;
extern const u32 lbl_8034AD24;
extern const u32 lbl_8034AD30;

#ifdef AWL_HOST
// Clang devirtualizes some calls on the embedded widget views.
void AwlSetWidgetPosition(ConsoleElement* element, const Point* position) {
    element->SetPosition(position);
}

void AwlSetWidgetDepth(ConsoleElement* element, f32 depth) {
    element->SetDepth(depth);
}
#endif

void ApplyConsoleItemPosition(ConsoleItem* self, const Point* point) {
    self->position.x = point->x;
    self->position.y = point->y;
    self->RefreshPosition();
}

void SetConsoleItemFirstOverlay(ConsoleItem* self, s32 kind) {
    self->firstKind = kind;
    if (self->firstKind != 3) {
        if (!self->first) {
            self->first = new ("ConsoleCommon.cpp", 713) Overlay(kind + 19, 5.0f + self->depth);
            self->first->SetPosition(&self->position);
        } else {
            self->first->Select(kind + 19);
            self->first->SetPosition(&self->position);
            self->first->SetDepth(5.0f + self->depth);
        }
    } else if (self->first) {
        delete self->first;
        self->first = NULL;
    }
}

void SetConsoleItemSecondOverlay(ConsoleItem* self, s32 kind) {
    self->secondKind = kind;
    if (self->secondKind != 1) {
        if (!self->second) {
            self->second = new ("ConsoleCommon.cpp", 747) Overlay(kind + 22, -5.0f + self->depth);
            self->second->SetPosition(&self->position);
        } else {
            self->second->Select(kind + 22);
            self->second->SetPosition(&self->position);
            self->second->SetDepth(-5.0f + self->depth);
        }
    } else if (self->second) {
        delete self->second;
        self->second = NULL;
    }
}

void SetConsoleItemMovement(ConsoleItem* self, bool enabled, f32 rate) {
    if (enabled) {
        self->flags |= lbl_8034AD18;
        self->rate = rate;
    } else {
        self->flags &= ~1;
        ApplyConsoleItemPosition(self, &self->target);
    }
}

void SetConsoleItemSpinZ(ConsoleItem* self, bool enabled, s32 frames) {
    if (enabled) {
        self->flags |= lbl_8034AD24;
        self->angularStep.z = 0.017453292f * (360.0f / frames);
    } else {
        self->flags &= ~8;
        Vec rotation = {self->rotation.x, self->rotation.y, 0.0f};
        SetVector(self->rotation, rotation);
    }
}

void SetConsoleItemSpinY(ConsoleItem* self, bool enabled, s32 frames) {
    if (enabled) {
        self->flags |= lbl_8034AD30;
        self->angularStep.y = 0.017453292f * (360.0f / frames);
    } else {
        self->flags &= ~16;
        Vec rotation = {self->rotation.x, 0.0f, self->rotation.z};
        SetVector(self->rotation, rotation);
    }
}

void UpdateConsoleItemPosition(ConsoleItem* self) {
    if (self->remaining.x > 0.05f || self->remaining.x < -0.05f) {
        f32 dx = self->remaining.x * self->rate;
        self->remaining.x -= dx;
        self->position.x += dx;
    } else {
        self->position.x = self->target.x;
    }
    if (self->remaining.y > 0.05f || self->remaining.y < -0.05f) {
        f32 dy = self->remaining.y * self->rate;
        self->remaining.y -= dy;
        self->position.y += dy;
    } else {
        self->position.y = self->target.y;
    }
    self->RefreshPosition();
}
}
