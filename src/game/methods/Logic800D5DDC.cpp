#include "game/CropLedger.h"
#include "game/CropItem.h"
#include "game/FrameEvents.h"

CropLedger::CropLedger()
    : first(20, 100), second(500000, 1000000), third(500000, 1000000), fourth(20, 100), timer(0),
      active(0) {
    gTasks->Register(this, 0xB000);
}

CropLedger::~CropLedger() {}

extern "C" const s32 seasonalFactor[4] = {10, 10, 10, 10};
#ifdef AWL_HOST
extern "C" s16 GetCropSpecies(const CropItem* crop);
#else
extern "C" s32 GetCropSpecies(const CropItem* crop);
#endif

extern "C" void UpdateSeasonalHybridPoints(CropLedger* self, u32 events) {
    if (events & 4) {
        f32 amount = self->third.value / 10000 - 50;
        amount *= amount * amount;
        amount *= seasonalFactor[gClock->Season()];
        amount /= 12500.0f;
        s32 delta = static_cast<s32>(amount);
        self->second.Add(delta);
    }
}

extern "C" {
extern const f32 floatNaN[];
extern const f32 floatInfinity[];
extern s32 lbl_8034778C;
}

// MSL's double precision square root refines the hardware estimate four times.
static inline f64 AmountRoot(f64 square) {
    if (square > 0.0) {
        f64 x = __frsqrte(square);
        x = 0.5 * x * (3.0 - square * (x * x));
        x = 0.5 * x * (3.0 - square * (x * x));
        x = 0.5 * x * (3.0 - square * (x * x));
        x = 0.5 * x * (3.0 - square * (x * x));
        return square * x;
    }
    if (square == 0.0) {
        return 0.0;
    }
    if (square) {
        return floatNaN[0];
    }
    return floatInfinity[0];
}

enum AmountClass { AmountNaN = 1, AmountInfinite, AmountZero, AmountNormal, AmountSubnormal };

static inline AmountClass ClassifyAmount(f64 value) {
    union {
        f64 number;
        s32 words[2];
    } bits;

    bits.number = value;
    switch (bits.words[0] & 0x7FF00000) {
    case 0x7FF00000:
        if ((bits.words[0] & 0xFFFFF) || bits.words[1]) {
            return AmountNaN;
        }
        return AmountInfinite;
    case 0:
        if ((bits.words[0] & 0xFFFFF) || bits.words[1]) {
            return AmountSubnormal;
        }
        return AmountZero;
    default:
        return AmountNormal;
    }
}

extern "C" void EaseCropDialoguePoints(CropLedger* self, u32 events) {
    if (events & 4) {
        f64 distance = lbl_8034778C - self->third;
        s32 direction = distance < 0.0 ? -1 : 1;
        f64 magnitude = __fabs(distance);
        f64 step = AmountRoot(AmountRoot(magnitude * magnitude));
        s32 delta;
        if (ClassifyAmount(step) == AmountNaN) {
            delta = 0;
        } else {
            delta = static_cast<s32>(step);
            delta *= direction;
        }
        self->third.Add(delta);
    }
}

extern "C" void DecayCropAppraisalGauge(CropLedger* self, u32 events) {
    if (events & 8) {
        s32 delta = self->fourth / 5;
        self->fourth.Subtract(delta);
    }
}

extern "C" void RecordCropSpecies(CropLedger* self, s32 item) {
    CropItem crop(item);
    s32 species = GetCropSpecies(&crop);
    if (species) {
        self->species[species].Set();
    }
}

extern "C" bool HasRecordedCropSpecies(CropLedger* self, s32 item) {
    CropItem crop(item);
    s32 species = GetCropSpecies(&crop);
    if (species) {
        return self->species[species].value != 0;
    }
    return false;
}
