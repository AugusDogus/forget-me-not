#include "sdk/aram.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <deque>
#include <stdexcept>
#include <string>

namespace {
// AramCache reserves the top of the 16 MiB device, after the 16 KiB
// SDK area and SoundManager's 10 MiB sample bank.
alignas(32) std::array<u8, 0x1000000> memory;
std::deque<ARQRequest*> queues[2];
} // namespace

void awl::aram::pump() {
    // A callback may immediately reuse the request for a new transfer.
    // Leave those submissions for the next retrace.
    std::size_t pending[]{queues[0].size(), queues[1].size()};
    for (int priority : {1, 0}) {
        auto& queue = queues[priority];
        for (auto remaining = pending[priority]; remaining && !queue.empty(); --remaining) {
            auto* request = queue.front();
            queue.pop_front();
            if (request->length) {
                if (request->type == ARQ_TO_ARAM) {
                    std::memcpy(memory.data() + request->destination,
                                reinterpret_cast<const void*>(request->source), request->length);
                } else {
                    std::memcpy(reinterpret_cast<void*>(request->destination),
                                memory.data() + request->source, request->length);
                }
            }
            if (request->callback) request->callback(request);
        }
    }
}

extern "C" {
u32 ARInit(u32*, u32) { return 0x4000; }
void ARQInit() {} // The queues are initialized once, before the first transfer.
u32 ARQGetChunkSize() { return 4096; }

u32 ARGetDMAStatus() {
    // ReadSoundSampleChunk polls this register without waiting for retrace.
    if (queues[0].empty() && queues[1].empty()) return 0;
    awl::aram::pump();
    return 1;
}

void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority, uaddr source,
                    uaddr destination, u32 length, ARQCallback callback) {
    const auto offset = type == ARQ_TO_ARAM ? destination : source;
    const auto buffer = type == ARQ_TO_ARAM ? source : destination;
    if (!request || type > ARQ_FROM_ARAM || priority > 1 || (length && !buffer) ||
        offset > memory.size() || length > memory.size() - offset) {
        throw std::runtime_error("Invalid ARAM transfer at " + std::to_string(offset) +
                                 " for " + std::to_string(length) + " bytes");
    }
    for (const auto& queue : queues) {
        if (std::find(queue.begin(), queue.end(), request) != queue.end()) {
            throw std::runtime_error("Cannot reuse an ARAM request while its transfer is pending");
        }
    }
    *request = {nullptr, owner, type, priority, source, destination, length, callback};
    queues[priority].push_back(request);
}
}
