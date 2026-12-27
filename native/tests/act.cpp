#include "actor_data.h"
#include "game/Skeleton.h"

#include <cstring>
#include <iostream>

int main(int argc, char** argv) try {
    using namespace actor_test;
    using awl::data::convertAct;
    check(argc == 2, "Pass the GYWEE9 ISO path");
    const awl::Disc disc(argv[1]);
    const auto raw = disc.file("boy_0.arc!boy_0.act");
    auto image = convertAct(raw);
    auto* actor = UnpackSkeleton(image.data());
    check(actor->version == 0xffffffff && actor->count == 55 && actor->root == actor->bones &&
              !std::strcmp(actor->paletteName, "Boy_0.gpl"), "Player skeleton header changed");
    auto* hip = actor->root->child;
    check(hip == actor->bones + 1 && hip->parent == actor->root && hip->next == actor->bones + 4 &&
              hip->next->previous == hip && hip->child == actor->bones + 2,
          "Bone links did not follow the widened record size");
    // The packed pose is overwritten in place. Translation starts at byte 32.
    const auto pose = awl::be32(raw, 32 + 28);
    check(hip->bind[0][3] == awl::bef32(raw, pose + 32) &&
              hip->bind[2][3] == awl::bef32(raw, pose + 40), "Bind transform changed");
    check(UnpackSkeleton(image.data())->root->child == hip, "ACT was relocated twice");

    auto attachment = convertAct(disc.entry("boy_0_subact.arc", 22));
    auto* held = UnpackSkeleton(attachment.data());
    check(held->userDataSize == 4 && held->Attachments()[0] == 41, "Incorrect attachment joint");
    reject(raw.first(raw.size() - 1), convertAct, "Accepted an unterminated palette name");
    awl::data::Buffer bad(raw.begin(), raw.end());
    bad[32 + 19] = 32; // Root child points back to the root.
    reject(bad, convertAct, "Accepted a cyclic skeleton");
} catch (const std::exception& error) {
    std::cerr << "ACT test failed. " << error.what() << '\n';
    return 1;
}
