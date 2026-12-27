#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ModelPreview.h"

extern "C" void CloseGplResource(GplResource**);

extern "C" void ReleasePreviewGround(ModelPreview* self) {
    if (self->ground) {
        ReleaseDisplayObject(&self->ground);
        self->ground = NULL;
    }
    if (self->groundResource) {
        CloseGplResource(&self->groundResource);
        self->groundResource = NULL;
    }
}
#else
extern "C" {
void ReleaseGplInstance(void*);
void CloseGplResource(void*);

void ReleasePreviewGround(u8* self) {
    if (Field<u32>(self, 0xAC) != 0U) {
        ReleaseGplInstance(self + 0xAC);
        Field<u32>(self, 0xAC) = 0U;
    }
    if (Field<u32>(self, 0xA8) != 0U) {
        CloseGplResource(self + 0xA8);
        Field<u32>(self, 0xA8) = 0U;
    }
}
}
#endif
