#pragma once

#include "data/formats.h"
#include "disc.h"

#include <stdexcept>

namespace actor_test {
inline void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

inline void reject(awl::Bytes raw, auto convert, const char* message) {
    try {
        convert(raw);
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error(message);
}
} // namespace actor_test
