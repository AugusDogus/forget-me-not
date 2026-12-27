#include "dolphin/gx.h"

#ifdef AWL_HOST
#include "wlp2/RoomTelevision.h"
typedef MenuTab RoomChannelIcon;
typedef RoomTelevision ChannelMenu;
#else
struct RoomChannelIcon {
    u8 header[0x64];
    bool selected;
    u8 rest[0x1F];
};

struct ChannelMenu {
    u8 field00[0x5C];
    RoomChannelIcon icons[4];
};
#endif

extern "C" {
void DrawSelectableMenuIcon(RoomChannelIcon*);

s32 DrawRoomTelevisionChannelIcons(ChannelMenu* self) {
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    for (s32 channel = 0; channel < 4; ++channel) {
        DrawSelectableMenuIcon(&self->icons[channel]);
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    return 0;
}
}
