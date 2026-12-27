#include "dolphin/types.h"

typedef union PairData {
    struct {
        u8 first;
        u8 second;
    } pair;
    u16 packed;
} PairData;

typedef struct ScorePair {
    u32 outer;
    u32 inner;
} ScorePair;

typedef struct RouteStep {
    u32 point;
    f32 cost;
} RouteStep;

// The action, wildlife and route handlers copy these zero values from small read-only data.
#ifdef __MWERKS__
#pragma section sdata_type ".sdata" ".sbss2"
#endif

const s32 emptyActionFirst;
const s32 emptyActionSecond;

const PairData actionPair;
const PairData actionTriplePair;
const u8 actionTripleThird;
const PairData alternateActionPair;

const ScorePair wildlifeScore;
const RouteStep initialRouteStep;
