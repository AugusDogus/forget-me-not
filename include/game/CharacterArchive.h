#ifndef GAME_CHARACTER_ARCHIVE_H
#define GAME_CHARACTER_ARCHIVE_H

#include "game/ActorModel.h"
#include "game/ResourceArchive.h"
#include "game/Texture.h"

struct FrameArchive;

struct ArchiveSlot {
    ResourceArchive archive;
    Skeleton* skeleton;
    GplResource* geometry;
    TexturePalette* palette;
    AnimationBank* animations;

    ~ArchiveSlot();
};

struct ArchiveSlot30 {
    ResourceArchive archive;
    TexturePalette* first;
    TexturePalette* second;

    ~ArchiveSlot30();
};

struct ArchiveSlot34 {
    ResourceArchive archive;
    Skeleton* skeleton;
    GplResource* geometry;
    FrameArchive* animation;

    ~ArchiveSlot34();
};

struct ArchiveSlot44 {
    ResourceArchive archive;
    Skeleton* skeleton;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
    FrameArchive* animation;

    ~ArchiveSlot44();
};

#endif
