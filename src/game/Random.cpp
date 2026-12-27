#include "game/Random.h"

static u32 seed;
static u8 minimum = 1;
static u8 maximum = 100;

#ifdef AWL_HOST
u32 AwlRandomState() { return seed; }
#endif

u32 NextRandom() {
    // Each half of the result uses the upper bits from one step.
    seed = seed * 1103515245 + 12345;
    u16 low = seed >> 16;
    seed = seed * 1103515245 + 12345;
    u16 high = seed >> 16;
    return (u32(high) << 16) | low;
}

u32 ChooseWeighted(const u8* weights, u32 count) {
    u8 roll = minimum + NextRandom() % (maximum - minimum + 1);
    u8 total = 0;
    for (u32 index = 0; index < count; ++index, ++weights) {
        if (*weights) {
            total += *weights;
            if (total >= roll) {
                return index;
            }
        }
    }
    return 0;
}
