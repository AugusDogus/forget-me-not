#include "game/Room.h"
#include "game/PlayerDirections.inl"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

ActionChoices::ActionChoices(s32 room, const Vec* position, const Vec* facing, s32 special,
                             s32 kind, s32 index, s32 mode, ItemId item)
    : room(room), position(*position), facing(*facing), id(kind, index), mode(mode), item(item),
      carried(0) {
    s32 source, target;
    switch (special) {
    default:
    case 0:
        source = GetItemCommandSource(this);
        target = GetPlayerCommandTarget(this, mode, room, position);
        break;
    case 1:
        source = GetItemCommandSource(this);
        target = GetMountedCommandTarget(this);
        break;
    }
    ResolvePlayerCommands(this, source, target);
}

ActionChoices::ActionChoices(s32 room, const Vec* position, const Vec* facing, s32 special,
                             s32 kind, s32 index, s32 mode, CarriedActorId carried)
    : room(room), position(*position), facing(*facing), id(kind, index), mode(mode), item(0),
      carried(carried) {
    s32 source, target;
    switch (special) {
    default:
    case 0:
        source = GetCarriedActorCommandSource(this);
        target = GetPlayerCommandTarget(this, mode, room, position);
        break;
    case 1:
        source = GetCarriedActorCommandSource(this);
        target = GetMountedCommandTarget(this);
        break;
    }
    ResolvePlayerCommands(this, source, target);
    if (id.kind == 0x1E) {
        MapChangePoint point(id.index);
        if (!CanCarryActorThroughMapChange(this, &point)) {
            ++aCommand;
        }
    }
}

TargetEvent::TargetEvent(s32 to, s32 from, s32 kind, saddr data, s32 item)
    : sender(from), kind(kind), data(data), item(item), target(to), type(-1), area(-1), room(0),
      position(origin), radius(0.0f) {}
