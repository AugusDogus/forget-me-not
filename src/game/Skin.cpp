#include "charPipeline/SKNControl.h"

template <class T>
static inline void Relocate(T*& field, void* base) {
    field = reinterpret_cast<T*>(reinterpret_cast<unsigned long>(field) +
                                 reinterpret_cast<unsigned long>(base));
}

SKNFile* LoadSkin(SKNFile* skin) {
    RelocateSkin(skin, 0);
    return skin;
}

void RelocateSkin(SKNFile* skin, void* base) {
    if (skin->relocated == 0xFF) {
        return;
    }
    skin->relocated = 0xFF;
    if (skin->singles) Relocate(skin->singles, skin);
    if (skin->doubles) Relocate(skin->doubles, skin);
    if (skin->accumulates) Relocate(skin->accumulates, skin);
    if (skin->clearSize) Relocate(skin->clearBase, base);
    if (skin->flushIndices) Relocate(skin->flushIndices, skin);

    // Sources, indices and weights live in the SKN file. Destinations
    // are relative to a separate vertex buffer selected at draw time.
    for (u32 i = 0; i < skin->singleCount; ++i) {
        SKN1List& group = skin->singles[i];
        Relocate(group.source, skin);
        Relocate(group.destination, base);
    }
    for (u32 i = 0; i < skin->doubleCount; ++i) {
        SKN2List& group = skin->doubles[i];
        Relocate(group.source, skin);
        Relocate(group.weights, skin);
        Relocate(group.destination, base);
    }
    for (u32 i = 0; i < skin->accumulateCount; ++i) {
        SKNAccList& group = skin->accumulates[i];
        Relocate(group.source, skin);
        Relocate(group.weights, skin);
        Relocate(group.indices, skin);
        Relocate(group.destination, base);
    }
    SKNInit();
}
