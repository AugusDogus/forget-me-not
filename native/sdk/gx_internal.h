#pragma once

#include "gx_renderer.h"
#include "dolphin/gx.h"

namespace awl::gx {
extern Stats counters;
inline void count() { ++counters.calls; }
} // namespace awl::gx
