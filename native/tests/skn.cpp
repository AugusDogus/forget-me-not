#include "actor_data.h"
#include "charPipeline/SKNControl.h"
#include "sdk/mtx.h"

#include <algorithm>
#include <array>
#include <iostream>

int main(int argc, char** argv) try {
    using namespace actor_test;
    using awl::data::convertSkn;
    check(argc == 2, "Pass the GYWEE9 ISO path");
    const awl::Disc disc(argv[1]);
    const auto raw = disc.file("boy_0.arc!boy_0.skn");
    auto image = awl::data::convert(raw, "BOY_0.SKN").value();
    auto* skin = LoadSkin(reinterpret_cast<SKNFile*>(image.data()));
    check(skin->singleCount == 29 && skin->doubleCount == 58 && skin->accumulateCount == 37 &&
              skin->quantization == 13 && skin->flushCount == 137, "Wrong player skin records");
    auto* source = skin->singles[0].source;
    check(LoadSkin(skin)->singles[0].source == source && !skin->singles[0].destination &&
              reinterpret_cast<std::uintptr_t>(skin->doubles[0].destination) == 9504,
          "Skin source and destination used the same relocation base");
    // Same independently computed reference pose as tests/skin.py. Rotate
    // positions and normals, adding 8 quantized units per bone to positions.
    Mtx matrices[55];
    for (int i = 0; i < 55; ++i) {
        PSMTXTrans(matrices[i], 8.0f * i / (1 << skin->quantization), 0, 0);
        matrices[i][0][0] = matrices[i][1][1] = 0;
        matrices[i][0][1] = -1;
        matrices[i][1][0] = 1;
    }
    alignas(32) s16 output[21984 / sizeof(s16)]{};
    SKNIt(matrices, skin, reinterpret_cast<Ptr>(output));
    auto matches = [&](unsigned index, std::array<s16, 6> expected) {
        return std::equal(expected.begin(), expected.end(), output + index * 6);
    };
    check(matches(0, {-494, 1469, -1160, -527, 4331, -6933}), "Incorrect single-bone skin");
    check(matches(792, {-6600, 467, 773, -2434, 904, 7767}), "Incorrect dual-bone skin");
    check(matches(1830, {-6330, -3979, 521, -6094, 977, 5382}), "Incorrect accumulated skin");
    reject(raw.first(128), convertSkn, "Accepted truncated SKN tables");
    awl::data::Buffer bad(raw.begin(), raw.end());
    bad[36 + 58] = 0xff;
    reject(bad, convertSkn, "Accepted an oversized locked-cache transfer");
} catch (const std::exception& error) {
    std::cerr << "SKN test failed. " << error.what() << '\n';
    return 1;
}
