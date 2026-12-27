#include "dolphin/types.h"

struct DistanceEntry {
    s32 actor;
    f32 squared;

    DistanceEntry() : actor(-1), squared(0.0f) {}

    ~DistanceEntry() {}

    static bool Before(const f32& a, const f32& b, bool descending) {
        if (descending)
            return a > b;
        return b > a;
    }

    static void Swap(DistanceEntry& a, DistanceEntry& b) {
        DistanceEntry temp;
        temp = a;
        a = b;
        b = temp;
    }
};

struct AnimalScores {
    virtual ~AnimalScores() {}

    u32 count;
    DistanceEntry entries[8];

    AnimalScores() : count(0) {}
};

extern "C" void SortAnimalDistanceRange(AnimalScores* scores, u32 start, u32 end, bool descending) {
    u32 count = end - start + 1;
    if (count <= 1)
        return;
    if (count <= 5) {
        u32 stop = end - 1;
        for (u32 i = start; i <= stop; ++i) {
            DistanceEntry& a = scores->entries[i];
            for (u32 j = i + 1; j <= end; ++j) {
                DistanceEntry& b = scores->entries[j];
                if (DistanceEntry::Before(b.squared, a.squared, descending))
                    DistanceEntry::Swap(a, b);
            }
        }
        return;
    }

    const DistanceEntry pivot = scores->entries[count / 2 + start];
    const f32 pivotScore = pivot.squared;
    const bool reverse = descending;

    u32 i = start;
    u32 j = end;
    while (true) {
        while (DistanceEntry::Before(scores->entries[i].squared, pivotScore, reverse))
            ++i;
        while (DistanceEntry::Before(pivotScore, scores->entries[j].squared, reverse))
            --j;
        if (i >= j)
            break;
        DistanceEntry::Swap(scores->entries[i], scores->entries[j]);
        ++i;
        --j;
    }
    if (i > start)
        SortAnimalDistanceRange(scores, start, i - 1, descending);
    if (i < end)
        SortAnimalDistanceRange(scores, i, end, descending);
}
