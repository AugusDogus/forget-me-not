#include "wlp1/NameEntry.h"

extern "C" {
void UpdateConsoleItemAnimation(NameSprite*);
void UpdateModelPreviewActors(ModelPreview*);

void UpdateNameEntryAnimations(NameEntry* self) {
    for (s32 i = 0; i < NameInput::Capacity; ++i) {
        UpdateConsoleItemAnimation(&self->letters[i]);
    }
    UpdateModelPreviewActors(&self->model);
}
}
