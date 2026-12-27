#ifndef GAME_TOOL_RACK_H
#define GAME_TOOL_RACK_H

#include "dolphin/types.h"

struct ToolRack {
    enum { Count = 22 };

    s32 Item(s32 slot) const;
    s32 UpgradedItem(s32 item) const;
    bool Active(s32 slot) const;
    bool HasItem(s32 item) const;
    bool Registered(s32 slot) const;
    bool Upgraded(s32 slot) const;
    void Register(s32 item);
    void Activate(s32 slot);
    void ActivateItem(s32 item);
    void Deactivate(s32 slot);
    void UpdateUpgrades();
    void ClearUpgrades();

#ifndef AWL_HOST
    u8 field00[8];
#endif
    u8 flags[Count];

private:
    bool Recognizes(s32 item) const;
    s32 Find(s32 item) const;
    void RegisterSlot(s32 slot);
};

#endif
