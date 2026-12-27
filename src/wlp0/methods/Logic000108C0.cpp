#include "game/Agc.h"
#include "game/Directions.h"
#include "game/VectorMath.h"
#include "game/Dvd.h"
#include "game/Gpl.h"
#include "game/Memory.h"
#include "game/Field.h"

extern "C" {
extern Agc boardSpriteAtlas;
extern const Vec unitScaleVector;
}

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "wlp0/BoardDisplay.h"
typedef BoardKey BoardEntry;

BoardSprite::BoardSprite(const BoardKey* key, f32 depth)
    : group(&boardSpriteAtlas), animation(&boardSpriteAtlas), key(key), depth(depth), enabled(true) {
    group.Select(key->root, key->group);
    animation.Select(key->root);
    group.position.z = animation.position.z = depth;
}
#else
struct BoardNode {
    virtual ~BoardNode() {}

    virtual void Draw() = 0;
    void ResetAlpha();
    Agc* resource;
    Vec position, rotation, scale;
    s16 alphaOffset[4];

    explicit BoardNode(Agc* agc) : resource(agc), position(origin), scale(unitScaleVector) {

        Vec angles = {0.0f, 0.0f, 0.0f};
        CopyVector(&rotation, &angles);
        ResetAlpha();
    }
};

template <class T> struct BoardElement : BoardNode {
    explicit BoardElement(Agc* agc) : BoardNode(agc), entry(0) {}

    virtual ~BoardElement() {}

    T* entry;
};

struct BoardGroup : BoardElement<AgcGroupData> {
    explicit BoardGroup(Agc* agc) : BoardElement(agc), mode(0), target(0), repeatLimit(0) {}

    virtual ~BoardGroup() {}

    void Draw();
    void Select(u32 root, u32 group);
    u32 mode, target, repeatLimit;
};

struct BoardAnimation : BoardElement<AgcRootData> {
    explicit BoardAnimation(Agc* agc) : BoardElement(agc), groupIndex(0), nextTime(0), repeats(0) {}

    virtual ~BoardAnimation() {}

    void Draw();
    void Select(u32 root);
    u32 rootIndex, groupIndex, nextTime, repeats;
};

struct BoardEntry {
    u16 root, group;
    bool animated;
};

struct ConsoleBoard {
    ConsoleBoard(const BoardEntry* key, f32 z);
    BoardGroup group;
    BoardAnimation animation;
    const BoardEntry* entry;
    f32 depth;
    bool enabled;
};

ConsoleBoard::ConsoleBoard(const BoardEntry* key, f32 z)
    : group(&boardSpriteAtlas), animation(&boardSpriteAtlas), entry(key), depth(z), enabled(true) {
    group.Select(key->root, key->group);
    Vec point = {0.0f, 0.0f, 0.0f};
    point.z = z;
    CopyVector(&group.position, &point);
    animation.Select(key->root);
    Vec frame = {0.0f, 0.0f, 0.0f};
    frame.z = z;
    CopyVector(&animation.position, &frame);
}
#endif
extern "C" {
u8* boardAgcBuffer;
TexturePalette* boardTexturePalette;

void LoadBoardGraphics() {
    DvdFile file("board.agc", 2);
    boardAgcBuffer = new ("ConsoleBoard.cpp", 45) u8[file.Size()];
#ifdef AWL_HOST
    file.ReadArchive(boardAgcBuffer, "board.agc");
#else
    file.Read(boardAgcBuffer, file.Size(), 0);
#endif
    file.Close();
    LoadTexturePalette(&boardTexturePalette, "board.tpl");
    boardSpriteAtlas.Set(reinterpret_cast<AgcHeader*>(boardAgcBuffer), boardTexturePalette);
}

#ifndef AWL_HOST
void ConstructBoardSprite(void*, const BoardEntry*, f32);
void ConstructMessageLayout(void*, s32, u32, u32);
#endif
BoardEntry lbl_1_data_1764 = {0, 33, false};
BoardEntry lbl_1_data_176C = {0, 32, false};
BoardEntry lbl_1_data_1774 = {0, 24, false};
#ifndef AWL_HOST
extern const u32 labelWhite;
extern const u32 labelBlack;
extern const u32 labelTransparent;

u8* ConstructBoardScoreboard(u8* self) {
    ConstructBoardSprite(self, &lbl_1_data_1774, 512.0f);
    ConstructMessageLayout(self + 0x98, 0, labelWhite, labelTransparent);
    Field<u8>(self, 0xF6) = Field<u8>(self, 0xF7) = 60;
    Field<u8>(self, 0xF4) = Field<u8>(self, 0xF5) = 0;
    Field<u32>(self, 0xEC) = Field<u32>(self, 0xF0) = labelBlack;
    Field<s32>(self, 0xE4) = 0;
    Field<s32>(self, 0xE8) = 23;
    return self;
}
#endif
}
