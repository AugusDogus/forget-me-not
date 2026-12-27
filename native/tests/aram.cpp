#include "sdk/aram.h"

#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
std::vector<u32> order;
std::array<u8, 64> output;

void complete(ARQRequest* request) {
    order.push_back(request->owner);
    if (request->owner == 1) {
        // AramFile can submit its next operation from its own callback.
        ARQPostRequest(request, 3, ARQ_FROM_ARAM, 0, request->destination,
                       reinterpret_cast<unsigned long>(output.data()), request->length, complete);
    }
}

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
} // namespace

int main() try {
    check(ARInit(nullptr, 0) == 0x4000, "Incorrect ARAM user memory base");
    ARQInit();
    check(ARQGetChunkSize() == 4096 && !ARGetDMAStatus(), "Incorrect initial ARQ state");
    std::array<u8, 64> source{};
    for (unsigned i = 0; i < source.size(); ++i) source[i] = i + 1;
    auto address = reinterpret_cast<unsigned long>(source.data());
    ARQRequest low{}, high{};
    ARQPostRequest(&low, 1, ARQ_TO_ARAM, 0, address, 0xffffc0, source.size(), complete);
    ARQPostRequest(&high, 2, ARQ_TO_ARAM, 1, address, 0xa04000, source.size(), complete);
    check(order.empty(), "Transfer completed on its caller's stack");
    awl::aram::pump();
    check(order == std::vector<u32>{2, 1} && !output[0], "Wrong priority or nested completion");
    check(ARGetDMAStatus() && !ARGetDMAStatus() && order.back() == 3 && output == source,
          "ARAM did not preserve the transfer across callbacks");
    try {
        ARQPostRequest(&high, 4, ARQ_FROM_ARAM, 0, 0xffffe0, address, source.size(), complete);
    } catch (const std::runtime_error&) {
        check(!ARGetDMAStatus(), "An invalid transfer changed the active queue");
        return 0;
    }
    throw std::runtime_error("An ARAM read crossed the device boundary");
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
