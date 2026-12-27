#ifndef DOLPHIN_ARQ_H
#define DOLPHIN_ARQ_H

#include "dolphin/types.h"

struct ARQRequest;
typedef void (*ARQCallback)(ARQRequest*);

struct ARQRequest {
    ARQRequest* next;
    u32 owner;
    u32 type;
    u32 priority;
    unsigned long source;
    unsigned long destination;
    u32 length;
    ARQCallback callback;
};

enum { ARQ_TO_ARAM = 0, ARQ_FROM_ARAM = 1 };

extern "C" void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority,
                               unsigned long source, unsigned long destination, u32 length,
                               ARQCallback callback);

#endif
