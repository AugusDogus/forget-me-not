#ifndef GAME_TEXTURE_BLOCKS_H
#define GAME_TEXTURE_BLOCKS_H

#include "game/Texture.h"

// Each translation unit keeps these four descriptors in its own read-only pool.
static const TextureBlock heightBlock = {3, 2, 7, 3, 1};
static const TextureBlock normalBlock = {2, 2, 3, 3, 2};
static const TextureBlock colorBlock = {2, 2, 3, 3, 2};
static const TextureBlock indexBlock = {3, 3, 7, 7, 1};

#endif
