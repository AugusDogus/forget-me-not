#include "game/ConsoleIcon.h"

extern "C" {
void SelectAgcAnimationRoot(AgcAnimation*, u32);
void SelectAgcGroup(AgcGroup*, u32, u32);
extern MenuIconKey consoleIconKeys[];

void SelectConsoleIcon(ConsoleIcon* self, s32 id) {
    self->id = id;
    const MenuIconKey& key = consoleIconKeys[self->id];
    SelectAgcGroup(&self->group, key.root, key.group);
    SelectAgcAnimationRoot(&self->animation, key.root);
}
}
