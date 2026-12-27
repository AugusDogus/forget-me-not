#include <cassert>
#include <cstddef>
#include "dolphin/mtx.h"
#include "game/PlayerCommands.h"

using namespace PlayerCommands;

extern "C" s32 GetActorArea(s32 room, const Vec* position);
extern "C" s32 GetAdjacentActorArea(s32 area, s32 direction);

static_assert(sizeof(ActionPair) == 0xAC, "command source stride");
static_assert(offsetof(ActionPair, y) == 0x56, "Y commands follow A commands");

static void commands() {
    const ActionPair& empty = playerCommands[1];
    assert(empty.a[8] == Mount && empty.a[Mounted] == Dismount && empty.y[Mounted] == 32);
    assert(empty.a[2] == TalkAnimal && empty.y[2] == Pet);
    assert(playerCommands[2].a[0] == TalkCarried && playerCommands[2].y[0] == PutDown);
    assert(playerCommands[3].a[0] == PutDown && playerCommands[3].y[0] == PetCarried);
    assert(playerCommands[4].a[0] == PutDown && playerCommands[4].y[0] == 0);
    for (s32 target = 0; target < TargetCount; ++target) {
        assert(playerCommands[0].a[target] == 0 && playerCommands[0].y[target] == 0);
        assert(playerCommands[24].y[target] == (target == Mounted ? 0 : Consume));
    }
    assert(playerCommands[7].a[52] == Refill);
    for (s32 source = 5; source < SourceCount; ++source) {
        const ActionPair& row = playerCommands[source];
        assert(row.a[0] == InspectItem && row.a[66] == Store);
        const bool seed = source == 14 || source == 15;
        const bool fieldTool = source == 5 || source == 7 || source == 17;
        const bool product = source == 22 || source == 23 || source == 29 || source == 30;
        assert(row.a[30] == (seed || fieldTool ? Use : Check));
        assert(row.a[ProductBox] == (product ? ShipProduct : Check));
        assert(row.a[CropBox] == (seed || source == 24 ? ShipCrop : Check));
        assert(row.a[RejectedShipment] == Check);
    }
}

static void searchAreas() {
    const f32 x[] = {0.0f, 54.0f, 99.0f, 152.97621f};
    const f32 z[] = {0.0f, 64.0f, 130.0f, 194.0f};
    const s32 dx[] = {1, 1, 0, -1, -1, -1, 0, 1};
    const s32 dz[] = {0, 1, 1, 1, 0, -1, -1, -1};
    for (s32 i = 0; i < 4; ++i) {
        for (s32 j = 0; j < 4; ++j) {
            Vec position = {x[i], 0.0f, z[j]};
            const s32 area = 1 + i * 4 + j;
            assert(GetActorArea(1, &position) == area);
            assert(GetActorArea(2, &position) == area);
            for (s32 direction = 0; direction < 8; ++direction) {
                const s32 nx = i + dx[direction], nz = j + dz[direction];
                const bool inside = nx >= 0 && nx < 4 && nz >= 0 && nz < 4;
                assert(GetAdjacentActorArea(area, direction) == (inside ? 1 + nx * 4 + nz : -1));
            }
        }
    }
    Vec origin = {};
    for (s32 room = 3; room <= 44; ++room) {
        assert(GetActorArea(room, &origin) == room + 14);
        assert(GetAdjacentActorArea(room + 14, 0) == -1);
    }
    assert(GetActorArea(0, &origin) == 0 && GetActorArea(45, &origin) == 0);
}

int main() {
    commands();
    searchAreas();
}
