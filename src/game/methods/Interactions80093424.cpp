#include "game/CropSave.h"
#include "game/Field.h"
#include "game/SaveDataManager.h"

#ifdef AWL_HOST
#include "sdk/crop_field.h"
#else
struct CropField;
struct CropPlant;
#endif

extern "C" {
void ResetCropGraphic(CropPlant*);
u32 NextRandomWord();
u32 GetPackedArrayValue(const PackedArray*, u32);
extern u16 lbl_8034A7D0;
extern u16 lbl_8034A7D2;
extern u16 lbl_8034A7D4;
extern u16 lbl_8034A7D6;

#ifdef AWL_HOST
void ResetCropDisplayPlants(CropField* field) {
    for (s32 i = 0; i < 4; ++i) {
        ResetCropGraphic(&field->plants[i]);
    }
}
#else
void ResetCropDisplayPlants(u8* field) {
    for (s32 i = 0; i < 4; ++i) {
        ResetCropGraphic(&Field<CropPlant>(field + i * 0x180, 0x460));
    }
}

#endif

void TransferCropSave(CropSave* crop, SaveStream* stream) {
    stream->Transfer(&crop->seed, sizeof(crop->seed));
    stream->Transfer(&crop->stage, sizeof(crop->stage));
    stream->Transfer(&crop->field07, sizeof(crop->field07));
    stream->Transfer(&crop->field08, sizeof(crop->field08));
    stream->Transfer(&crop->water, sizeof(crop->water));
    stream->Transfer(&crop->fertilizer, sizeof(crop->fertilizer));
    stream->Transfer(&crop->stageProgress, sizeof(crop->stageProgress));
    stream->Transfer(&crop->growth, sizeof(crop->growth));
    stream->Transfer(&crop->progress7, sizeof(crop->progress7));
    stream->Transfer(&crop->timer8, sizeof(crop->timer8));
    stream->Transfer(&crop->timer9, sizeof(crop->timer9));
    stream->Transfer(&crop->field21, sizeof(crop->field21));
    stream->Transfer(&crop->tick, sizeof(crop->tick));
    stream->TransferBits(&crop->flags);
    stream->TransferBits(&crop->previous);
    for (u32 i = 0; i < 32; ++i) {
#ifdef AWL_HOST
        // The console saved the slot's vtable address after its four data
        // bytes. Never serialize a host pointer or install one from a save.
        struct SavedSlot {
            CropSlotData data;
            u32 table;
        };
        _Static_assert(sizeof(SavedSlot) == 8, "Unexpected crop slot size");
        SavedSlot record = {crop->slots[i], 0x80297CCC};
        stream->Transfer(&record, sizeof(record));
        if (stream->mode == SaveStream::Read) {
            static_cast<CropSlotData&>(crop->slots[i]) = record.data;
        }
#else
        stream->Transfer(&crop->slots[i], sizeof(CropSlot));
#endif
    }
}

bool RollCropCrowdingExpiry(const CropSave* crop) {
    if (GetPackedArrayValue(&crop->flags, 8)) {
        u16 minimum = lbl_8034A7D0;
        u16 expiry = minimum + NextRandomWord() % (lbl_8034A7D2 - minimum + 1);
        return expiry <= crop->timer8;
    }
    return false;
}

bool RollUnsuitableCropExpiry(const CropSave* crop) {
    if (GetPackedArrayValue(&crop->flags, 9)) {
        u16 minimum = lbl_8034A7D4;
        u16 expiry = minimum + NextRandomWord() % (lbl_8034A7D6 - minimum + 1);
        return expiry <= crop->timer9;
    }
    return false;
}
}
