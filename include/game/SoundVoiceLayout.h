#ifndef GAME_SOUND_VOICE_LAYOUT_H
#define GAME_SOUND_VOICE_LAYOUT_H

#include "game/List.h"

// The control lists share a link and voice prefix. A sequence stores its
// group and song in the same four bytes used for an effect and its padding.
namespace SoundVoiceLayout {
enum Offset {
    Effect = sizeof(ListNode<void>),
    Song = Effect + sizeof(u16),
    Id = Effect + sizeof(u32),
    Output = Id + sizeof(u32),
    Data = Output + sizeof(u32*),
    Parameters = Data + sizeof(void*)
};
}

#endif
