#include "game/Memory.h"
#include "game/Random.h"
#include "dolphin/mtx.h"

void* operator new(size_t, void*);

extern "C" {
extern u32 lbl_803484C8;
extern u32 lbl_803484CC;

Vec UnpackMotionPosition(u32 packed) {
    Vec point = {0.0f, 0.0f, 0.0f};
    point.x = (s16)(packed >> 16) / 16.0f;
    point.z = (s16)(packed & 0xFFFF) / 16.0f;
    return point;
}
}

namespace Choices {
struct Entry {
    u8 count;
    u8 offset;
    u16 weights;
};

struct Data {
    u8 prefix[0x18];
    const Entry* entries;
    const u8* values;
    const u8* weights;
};

struct Group {
    virtual ~Group();
    const Entry* entry;
    const Data* data;
    Group(u32 index, const Data* source);

    bool Empty() const {
        return !entry || !data;
    }
};

Group::Group(u32 index, const Data* source) : entry(NULL), data(source) {
    if (data != NULL) {
        entry = &source->entries[index];
    }
}

extern "C" s32 GetMotionGroupActionId(const Group* group, u32 index) {
    if (!group->Empty()) {
        const Data* data = group->data;
        if (index >= group->entry->count)
            return -1;
        return data->values[group->entry->offset + index];
    }
    return -1;
}

struct Weights {
    virtual ~Weights();
    u32 count;
    const u8* weights;
    const Data* data;

    Weights(u32 offset, u32 length, const Data* source);

    bool Empty() const {
        return !weights || !data;
    }
};

Weights::Weights(u32 offset, u32 length, const Data* source)
    : count(length), weights(NULL), data(source) {
    if (data != NULL) {
        weights = data->weights + offset;
    }
}

#ifdef AWL_HOST
extern "C" u32 SelectResidentWeight(const u8* weights, u32 count) {
    const u32 low = lbl_803484C8;
    const u32 roll = low + NextRandom() % (lbl_803484CC - low + 1);
    u32 sum = 0;
    for (u32 i = 0; i < count; ++i) {
        sum += weights[i];
        if (sum >= roll) return i;
    }
    return count;
}

extern "C" u32 SelectWeightedMotionIndex(const Weights* choice) {
    if (choice->Empty()) return choice->count;
    return SelectResidentWeight(choice->weights, choice->count);
}
#else
extern "C" u32 SelectWeightedMotionIndex(const Weights* choice) {
    if (!choice->Empty()) {
        const u8* weights = choice->weights;
        u32 low = lbl_803484C8;
        u32 sum = 0;
        u32 roll = low + NextRandom() % (lbl_803484CC - low + 1);
        for (u32 i = 0; i < choice->count; ++i) {
            sum += weights[i];
            if (sum >= roll)
                return i;
        }
    }
    return choice->count;
}

#endif

struct Source {
    u32 table;
    const void* record;
    const Data* data;
    s32 type;
    u32 count;
    u32 storage[2];
};

struct Destination;

struct Reader {
    virtual ~Reader();
    virtual u16 First() const;
    virtual u16 Second() const;
    virtual u8 Third() const;
    virtual s32 Id(s32 kind) const;
    virtual Destination Position() const;
    virtual Weights GetWeights() const;
    virtual Group GetGroup() const;
    Source* source;

    explicit Reader(Source* source) : source(source) {}
};

struct GroupReader : Reader {
    explicit GroupReader(Source* source) : Reader(source) {}

    virtual ~GroupReader();
    virtual u16 First() const;
    virtual u16 Second() const;
    virtual u8 Third() const;
    virtual s32 Id(s32 kind) const;
    virtual Destination Position() const;
    virtual Weights GetWeights() const;
    virtual Group GetGroup() const;
};

struct WeightReader : Reader {
    explicit WeightReader(Source* source) : Reader(source) {}

    virtual ~WeightReader();
    virtual Weights GetWeights() const;
};

struct PositionReader : Reader {
    explicit PositionReader(Source* source) : Reader(source) {}

    virtual ~PositionReader();
    virtual s32 Id(s32 kind) const;
    virtual Destination Position() const;
    virtual Weights GetWeights() const;
};

struct DefaultReader : Reader {
    explicit DefaultReader(Source* source) : Reader(source) {}

    virtual ~DefaultReader();
};

Reader::~Reader() {}
DefaultReader::~DefaultReader() {}
PositionReader::~PositionReader() {}
WeightReader::~WeightReader() {}
GroupReader::~GroupReader() {}

extern "C" void ConstructMotionCommandReader(Source* source) {
    switch (source->type) {
    case 1:
        new (source->storage) GroupReader(source);
        break;
    case 2:
        new (source->storage) WeightReader(source);
        break;
    case 3:
        new (source->storage) PositionReader(source);
        break;
    default:
        new (source->storage) DefaultReader(source);
        break;
    }
}
} // namespace Choices
