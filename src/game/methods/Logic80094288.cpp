#include "game/PlotActor.h"

PlotActor::PlotActor() : LinkedActor(-1, -1, -1) {}

PlotActor::~PlotActor() {}

struct CropRowMask : BitMask<5> {
    CropRowMask();
};

CropRowMask::CropRowMask() {
    Clear();
}

struct CropRing;
extern "C" void ReleaseRingBufferStorage(CropRing*);

struct CropRing {
    u8 fields[0x20];

    virtual ~CropRing() {
        ReleaseRingBufferStorage(this);
    }
};

struct CropPool {
    virtual ~CropPool();
    u8 fields[0x20];
    CropRing ring;
};

CropPool::~CropPool() {}
