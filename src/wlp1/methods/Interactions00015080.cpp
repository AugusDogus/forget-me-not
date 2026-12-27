#include "wlp1/NameEntry.h"

extern "C" {
#ifdef AWL_HOST
void UpdateConsoleItemAnimation(ConsoleItem*);
#else
void UpdateConsoleItemAnimation(NameSprite*);
#endif
void UpdateModelPreviewActors(ModelPreview*);

void UpdateNameEntryAnimations(NameEntry* self) {
    for (s32 i = 0; i < NameInput::Capacity; ++i) {
        UpdateConsoleItemAnimation(&self->letters[i]);
    }
    UpdateModelPreviewActors(&self->model);
}
}
