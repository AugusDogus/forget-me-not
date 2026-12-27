#include "game/Field.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#endif

extern "C" {
extern const u32 lbl_8034B868;
extern const u32 lbl_8034B86C;

#ifdef AWL_HOST
void ResetDogFeedingTimer(MotionActor* self) {
    self->hours = 0;
    u32 minimum = lbl_8034B868;
    self->hourLimit = minimum + NextRandom() % (lbl_8034B86C - minimum + 1);
    self->pending = false;
#else
void ResetDogFeedingTimer(void* self) {
    Field<u32>(self, 0x168) = 0;
    u32 minimum = lbl_8034B868;
    Field<u32>(self, 0x16C) = minimum + NextRandom() % (lbl_8034B86C - minimum + 1);
    Field<bool>(self, 0x170) = false;
#endif
}
}
